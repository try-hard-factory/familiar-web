#include "handlers.h"

#include "cache.h"
#include "config.h"
#include "db.h"
#include "hashing.h"
#include "netbudget.h"
#include "netmask.h"
#include "ratelimit.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <functional>
#include <optional>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

namespace fam {

namespace {

constexpr int kAcceptedSchema = 1;
// The shape of what /v1/public and /v1/stats ANSWER with, which is a
// different thing from the schema of the report they accept above.
// Bumped to 2 when the fields were renamed: a consumer that pins 1 is
// better off refusing than reading "launches" out of a body that no
// longer has it.
constexpr int kResponseSchema = 2;
// Every day on record. The series is one row per (day, version), so a
// year is roughly a thousand rows - a dashboard wants the whole history
// and truncating it would silently cut the chart short instead of
// erroring. Db::stats() maps this to an unbounded query.
constexpr int kRecentDaysReturned = 0;
constexpr std::size_t kUuidLength = 36;
constexpr std::size_t kMaxVersionLength = 32;

bool is_lower_hex(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
}

// The aggregate both /v1/stats and /v1/public answer with. The
// operational counter that only the operator cares about is added by
// the token-protected handler, not here.
nlohmann::json stats_payload(const Db::Stats& stats)
{
    nlohmann::json out;
    // Versioned because this is something other people's code may read:
    // a consumer can then tell a renamed field from one it simply did
    // not know about.
    out["schema"] = kResponseSchema;
    out["generated"] = utc_today();
    out["total_installs"] = stats.totalInstalls;
    out["total_reports"] = stats.totalLaunches;
    out["active_installs_30d"] = stats.activeInstalls30d;

    // Named for what it is: a SNAPSHOT of where every install is right
    // now, by the version it reported last. An install moves between
    // entries when it updates, and a version nobody runs any more is
    // absent rather than zero. The entries always sum to
    // total_installs.
    auto versions = nlohmann::json::array();
    for (const auto& row : stats.byVersion) {
        versions.push_back(
            {{"version", row.version}, {"installs", row.installs}});
    }
    out["installs_by_current_version"] = std::move(versions);

    // And this one is the LEDGER: one entry per (day, version), never
    // rewritten once its day is over.
    //
    // "reporting_days" rather than the column's own name, "launches":
    // the number counts days on which an install reported, not times
    // the application was opened, because a client reports at most once
    // a calendar day however often it is started. Calling it launches
    // invited exactly the misreading it sounds like - the column keeps
    // the old name, this is the vocabulary other people read.
    auto days = nlohmann::json::array();
    for (const auto& row : stats.recentDays) {
        days.push_back({{"day", row.day},
                        {"version", row.version},
                        {"reporting_days", row.launches},
                        {"new_installs", row.newInstalls}});
    }
    out["daily"] = std::move(days);
    return out;
}

std::string_view trim(std::string_view value)
{
    const auto notSpace = [](unsigned char c) { return std::isspace(c) == 0; };
    while (!value.empty()
           && !notSpace(static_cast<unsigned char>(value.front()))) {
        value.remove_prefix(1);
    }
    while (!value.empty()
           && !notSpace(static_cast<unsigned char>(value.back()))) {
        value.remove_suffix(1);
    }
    return value;
}

} // namespace

bool is_valid_install_id(std::string_view value)
{
    if (value.size() != kUuidLength) {
        return false;
    }
    // 8-4-4-4-12 lowercase hex.
    constexpr std::size_t kDashPositions[] = {8, 13, 18, 23};
    for (std::size_t i = 0; i < value.size(); ++i) {
        const bool shouldBeDash = std::find(std::begin(kDashPositions),
                                            std::end(kDashPositions),
                                            i)
                                  != std::end(kDashPositions);
        if (shouldBeDash) {
            if (value[i] != '-') {
                return false;
            }
        } else if (!is_lower_hex(value[i])) {
            return false;
        }
    }
    return true;
}

bool is_valid_version(std::string_view value)
{
    if (value.empty() || value.size() > kMaxVersionLength) {
        return false;
    }
    return std::all_of(value.begin(), value.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z')
               || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '+'
               || c == '_';
    });
}

std::string rate_limit_key(const http::Request& request, const Config& config)
{
    if (config.trustProxy) {
        const std::string forwarded = request.header("X-Forwarded-For");
        if (!forwarded.empty()) {
            // The header is a comma-separated chain; the left-most entry
            // is the original client as the trusted proxy saw it.
            const auto comma = forwarded.find(',');
            const std::string_view first
                = comma == std::string::npos
                      ? std::string_view(forwarded)
                      : std::string_view(forwarded).substr(0, comma);
            const std::string_view trimmed = trim(first);
            if (!trimmed.empty()) {
                return std::string(trimmed);
            }
        }
    }
    return request.clientIp;
}

http::Response handle_launch(const http::Request& request, Deps deps)
{
    if (request.body.size() > deps.config.maxBodyBytes) {
        return http::Response::error(413, "body too large");
    }

    if (!deps.rateLimiter.allow(rate_limit_key(request, deps.config))) {
        return http::Response::error(429, "too many requests");
    }

    nlohmann::json payload;
    try {
        // Not the throwing parse: a malformed body is an ordinary 400,
        // not an exception to unwind through the backend.
        payload = nlohmann::json::parse(request.body, nullptr, false);
    } catch (const std::exception&) {
        return http::Response::error(400, "malformed body");
    }
    if (payload.is_discarded() || !payload.is_object()) {
        return http::Response::error(400, "expected a JSON object");
    }

    // find() plus an explicit type check, NOT value(). nlohmann's
    // value() throws json::type_error when the key exists with the
    // wrong type, so {"schema":"1"} came back as a 500 - a client
    // sending the wrong type is a bad request, not a server fault.
    // Measured before this was written: that exact body returned 500
    // and logged "type must be number, but is string".
    const auto schemaIt = payload.find("schema");
    if (schemaIt == payload.end() || !schemaIt->is_number_integer()
        || schemaIt->get<std::int64_t>() != kAcceptedSchema) {
        return http::Response::error(400, "unsupported schema");
    }

    const auto installIdIt = payload.find("install_id");
    if (installIdIt == payload.end() || !installIdIt->is_string()
        || !is_valid_install_id(installIdIt->get<std::string>())) {
        return http::Response::error(400, "install_id is not a lowercase UUID");
    }
    const auto installId = installIdIt->get<std::string>();

    const auto versionIt = payload.find("version");
    if (versionIt == payload.end() || !versionIt->is_string()
        || !is_valid_version(versionIt->get<std::string>())) {
        return http::Response::error(400, "version is not acceptable");
    }
    const auto version = versionIt->get<std::string>();

    const std::string idHash = install_id_hash(deps.db.salt(), installId);
    const std::string day = utc_today();

    // Same source as the rate-limit key, so the two agree about who is
    // calling - including behind a trusted proxy.
    const std::string network = network_prefix(
        rate_limit_key(request, deps.config));

    Db::LaunchRequest launch;
    launch.idHash = idHash;
    launch.version = version;
    launch.day = day;
    launch.networkMayCreateInstall = deps.netBudget.would_allow(network, day);
    launch.maxNewInstallsPerDay = deps.config.maxNewInstallsPerDay;

    Db::Launch outcome = Db::Launch::Returning;
    std::string error;
    if (!deps.db.record_launch(launch, outcome, error)) {
        // Logged for the operator but not returned to the client -
        // SQLite error text can name file paths. Without this line the
        // failure is a bare 500 with no way to find out why, which is
        // how the "SQL statements in progress" bug in Db::record_launch
        // stayed invisible until it was reproduced by hand.
        std::fprintf(stderr, "record_launch failed: %s\n", error.c_str());
        return http::Response::error(500, "could not record launch");
    }

    // Consumed only once the database has confirmed a row was actually
    // created. Asking first and consuming after is why would_allow()
    // does not consume: a returning install must cost no budget, and
    // whether an install is new is something only the database knows.
    if (outcome == Db::Launch::New) {
        deps.netBudget.consume(network, day);
    }

    // The answer to the client is 204 either way. A refused new install
    // is not the client's problem to solve and telling it apart would
    // only tell someone probing the cap exactly where it sits; the
    // operator sees it as launches climbing while new_installs does not.

    // No body: the client has nothing to do with the answer, and a
    // response body would only invite clients to start depending on it.
    return http::Response::empty(204);
}

http::Response handle_stats(const http::Request& request, Deps deps)
{
    if (deps.config.statsToken.empty()) {
        // Should be unreachable - main() does not route this endpoint
        // when no token is configured. Kept so that a future caller
        // cannot accidentally expose it.
        return http::Response::error(404, "not found");
    }

    constexpr std::string_view kBearer = "Bearer ";
    const std::string authorization = request.header("Authorization");
    if (authorization.size() <= kBearer.size()
        || std::string_view(authorization).substr(0, kBearer.size())
               != kBearer) {
        return http::Response::error(401, "unauthorized");
    }
    const std::string_view presented
        = std::string_view(authorization).substr(kBearer.size());
    if (!constant_time_equals(presented, deps.config.statsToken)) {
        return http::Response::error(401, "unauthorized");
    }

    std::string error;
    const auto stats = deps.db.stats(kRecentDaysReturned, error);
    if (!stats) {
        return http::Response::error(500, "could not read stats");
    }

    nlohmann::json out = stats_payload(*stats);
    // Operational, not analytical: how many networks the in-memory
    // budget is currently tracking, which is also a rough gauge of
    // whether anything odd is going on. Resets on restart, like the
    // budget itself. The public endpoint does not carry it - it says
    // something about the server, not about the application.
    out["tracked_networks"] = deps.netBudget.tracked_networks();

    // No cache headers and no CORS header here on purpose: this is the
    // endpoint that answers what the public one deliberately does not,
    // and a cached copy of it is a copy of privileged output.
    return http::Response::json(200, out.dump());
}

http::Response handle_public(const http::Request& request, PublicDeps deps)
{
    if (!deps.rateLimiter.allow(rate_limit_key(request, deps.config))) {
        return http::Response::error(429, "too many requests");
    }

    const auto entry
        = deps.cache.fetch(std::chrono::steady_clock::now(),
                           [&deps]() -> std::optional<std::string> {
                               std::string error;
                               const auto stats
                                   = deps.db.stats(kRecentDaysReturned, error);
                               if (!stats) {
                                   std::fprintf(stderr,
                                                "stats failed: %s\n",
                                                error.c_str());
                                   return std::nullopt;
                               }
                               return stats_payload(*stats).dump();
                           });
    if (!entry) {
        return http::Response::error(500, "could not read stats");
    }

    const std::string cacheControl = "public, max-age="
                                     + std::to_string(deps.cache.ttl().count());

    // A matching validator means the caller already has this exact
    // body, so it gets no body at all. The ETag and Cache-Control are
    // repeated on the 304 because a 304 refreshes the cached entry's
    // freshness, and one without them tells the caller nothing about
    // how long the copy it just revalidated stays good.
    if (!entry->etag.empty() && request.header("If-None-Match") == entry->etag) {
        return http::Response::empty(304)
            .with("ETag", entry->etag)
            .with("Cache-Control", cacheControl)
            .with("Access-Control-Allow-Origin", "*");
    }

    // Open CORS, on this endpoint only. The data is public, the caller
    // sends no cookies and no credentials, and pinning one exact origin
    // would break www., a staging host and a frontend served from
    // localhost while it is being written. A plain GET with no custom
    // request headers is a CORS "simple request", so there is no
    // preflight to answer and no OPTIONS route to add.
    return http::Response::json(200, entry->body)
        .with("ETag", entry->etag)
        .with("Cache-Control", cacheControl)
        .with("Access-Control-Allow-Origin", "*")
        .with("X-Content-Type-Options", "nosniff");
}

http::Response handle_health(const http::Request& /*request*/)
{
    nlohmann::json out;
    out["status"] = "ok";
    out["backend"] = std::string(http::backend_name());
    return http::Response::json(200, out.dump());
}

} // namespace fam
