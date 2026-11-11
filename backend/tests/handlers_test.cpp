#include "support/temp_db.h"

#include "cache.h"
#include "config.h"
#include "handlers.h"
#include "hashing.h"
#include "http/server.h"
#include "netbudget.h"
#include "ratelimit.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

// Handlers are plain functions of (request, deps) -> response, so every
// status code below is produced without a socket, a port or a backend.
// That is the whole argument for the seam in http/server.h, and these
// tests are what cashes it in: see tests/fake_backend.cpp.

namespace {

constexpr char kValidId[] = "0842050c-1917-462a-b2e5-9fbcdb75cebb";

fam::http::Request launch_request(std::string body)
{
    fam::http::Request request;
    request.method = fam::http::Method::Post;
    request.path = "/v1/launch";
    request.body = std::move(body);
    request.clientIp = "10.0.0.1";
    request.headers.emplace("Content-Type", "application/json");
    return request;
}

std::string valid_body(const std::string& version = "0.0.17")
{
    return std::string(R"({"schema":1,"install_id":")") + kValidId
           + R"(","version":")" + version + R"("})";
}

class HandlersTest : public TempDbTest
{
protected:
    void SetUp() override
    {
        TempDbTest::SetUp();
        config_.statsToken = "test-token";
        limiter_ = std::make_unique<fam::RateLimiter>(100, 64);
        // Both caps off unless a test turns one on, so the rest of the
        // file is not quietly measuring a budget it never mentioned.
        config_.maxNewInstallsPerDay = 0;
        budget_ = std::make_unique<fam::NetBudget>(0, 64);
    }

    fam::Deps deps() { return fam::Deps{*db_, *limiter_, *budget_, config_}; }

    fam::Config config_;
    std::unique_ptr<fam::RateLimiter> limiter_;
    std::unique_ptr<fam::NetBudget> budget_;
};

// Reading a header off a const Response: map::operator[] is not const,
// and .at() throws on a header a test is checking the absence of.
std::string header_of(const fam::http::Response& response, std::string_view name)
{
    const auto it = response.headers.find(name);
    return it == response.headers.end() ? std::string{} : it->second;
}

fam::http::Request public_request()
{
    fam::http::Request request;
    request.method = fam::http::Method::Get;
    request.path = "/v1/public";
    request.clientIp = "10.0.0.1";
    return request;
}

// The public endpoint needs a response cache and nothing else new. The
// TTL is zero here so each test answers from the database it just wrote
// to; the cache's own expiry is tested in cache_test.cpp with a fake
// clock rather than by waiting.
class PublicHandlersTest : public HandlersTest
{
protected:
    void SetUp() override
    {
        HandlersTest::SetUp();
        cache_ = std::make_unique<fam::ResponseCache>(std::chrono::seconds(0));
    }

    fam::PublicDeps publicDeps()
    {
        return fam::PublicDeps{*db_, *limiter_, *cache_, config_};
    }

    std::unique_ptr<fam::ResponseCache> cache_;
};

} // namespace

// ─── POST /v1/launch ──────────────────────────────────────────────────

// 204 with no body at all: the client has nothing to do with the
// answer, and a body would invite clients to start depending on one.
TEST_F(HandlersTest, ValidLaunchIsRecordedAndAnsweredWith204)
{
    const auto response = fam::handle_launch(launch_request(valid_body()),
                                             deps());
    EXPECT_EQ(response.status, 204);
    EXPECT_TRUE(response.body.empty());
    EXPECT_TRUE(response.contentType.empty());

    std::string error;
    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 1);
    EXPECT_EQ(stats->totalLaunches, 1);
}

// The privacy claim, asserted against the database rather than the
// comment: what lands in storage is a salted hash, and the id the
// client sent is not recoverable from the row.
TEST_F(HandlersTest, TheStoredRowHoldsASaltedHashNotTheId)
{
    ASSERT_EQ(fam::handle_launch(launch_request(valid_body()), deps()).status,
              204);

    // Re-deriving the hash the same way the handler does must match the
    // existing install rather than create a second one.
    std::string error;
    const std::string expected = fam::install_id_hash(db_->salt(), kValidId);
    fam::Db::LaunchRequest again;
    again.idHash = expected;
    again.version = "0.0.17";
    again.day = "2026-11-08";
    fam::Db::Launch outcome = fam::Db::Launch::New;
    ASSERT_TRUE(db_->record_launch(again, outcome, error)) << error;
    EXPECT_EQ(outcome, fam::Db::Launch::Returning);
    // A hash derived with a different salt would be a different install.
    EXPECT_NE(expected, fam::install_id_hash("other-salt", kValidId));
}

// Regression test for a real bug: these went through nlohmann's
// value(), which THROWS json::type_error when a key exists with the
// wrong type. {"schema":"1"} therefore came back as a 500 - a server
// fault for what is plainly a bad request. All of these must be 400.
TEST_F(HandlersTest, WrongTypesAndMalformedBodiesAreAllBadRequests)
{
    const std::vector<std::string> bodies = {
        // schema with the wrong type, or the wrong value
        R"({"schema":"1","install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":"1.0"})",
        R"({"schema":1.5,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":"1.0"})",
        R"({"schema":true,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":"1.0"})",
        R"({"schema":null,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":"1.0"})",
        R"({"schema":2,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":"1.0"})",
        // install_id with the wrong type, or not a canonical UUID
        R"({"schema":1,"install_id":12345,"version":"1.0"})",
        R"({"schema":1,"install_id":["a"],"version":"1.0"})",
        R"({"schema":1,"install_id":"not-a-uuid","version":"1.0"})",
        R"({"schema":1,"install_id":"0842050C-1917-462A-B2E5-9FBCDB75CEBB","version":"1.0"})",
        R"({"schema":1,"install_id":"{0842050c-1917-462a-b2e5-9fbcdb75cebb}","version":"1.0"})",
        R"({"schema":1,"install_id":"0842050c19174 62ab2e59fbcdb75cebb","version":"1.0"})",
        // version with the wrong type, empty, or illegal characters
        R"({"schema":1,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":17})",
        R"({"schema":1,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":false})",
        R"({"schema":1,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":""})",
        R"({"schema":1,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":"0.0.17; DROP TABLE installs"})",
        // missing keys
        R"({"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb","version":"1.0"})",
        R"({"schema":1,"version":"1.0"})",
        R"({"schema":1,"install_id":"0842050c-1917-462a-b2e5-9fbcdb75cebb"})",
        R"({})",
        // not an object at all, or not JSON at all
        R"([{"schema":1}])",
        R"("a string")",
        "42",
        "null",
        "",
        "{",
        "not json",
    };

    for (const auto& body : bodies) {
        const auto response = fam::handle_launch(launch_request(body), deps());
        EXPECT_EQ(response.status, 400) << "body: " << body;
        // Every failure answers in the same envelope, and the message
        // never carries anything from the request back to the client.
        const auto parsed = nlohmann::json::parse(response.body, nullptr, false);
        ASSERT_FALSE(parsed.is_discarded()) << "body: " << body;
        EXPECT_TRUE(parsed.contains("error")) << "body: " << body;
    }

    std::string error;
    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 0);
    EXPECT_EQ(stats->totalLaunches, 0);
}

TEST_F(HandlersTest, OversizedBodyIsRefusedBeforeAnythingElse)
{
    config_.maxBodyBytes = 64;
    const auto response
        = fam::handle_launch(launch_request(std::string(65, 'x')), deps());
    EXPECT_EQ(response.status, 413);
}

TEST_F(HandlersTest, RateLimitRefusesOnceTheWindowIsSpent)
{
    limiter_ = std::make_unique<fam::RateLimiter>(2, 64);
    EXPECT_EQ(fam::handle_launch(launch_request(valid_body()), deps()).status,
              204);
    EXPECT_EQ(fam::handle_launch(launch_request(valid_body()), deps()).status,
              204);
    EXPECT_EQ(fam::handle_launch(launch_request(valid_body()), deps()).status,
              429);
}

// ─── the rate-limit key ───────────────────────────────────────────────

TEST_F(HandlersTest, ForwardedForIsIgnoredUnlessTheProxyIsTrusted)
{
    auto request = launch_request(valid_body());
    request.headers.emplace("X-Forwarded-For", "203.0.113.9");

    // Default: trusting the header would let any client pick its own
    // bucket and make rate limiting decorative.
    EXPECT_EQ(fam::rate_limit_key(request, config_), "10.0.0.1");

    config_.trustProxy = true;
    EXPECT_EQ(fam::rate_limit_key(request, config_), "203.0.113.9");
}

TEST_F(HandlersTest, TrustedForwardedForTakesTheLeftmostEntry)
{
    config_.trustProxy = true;
    auto request = launch_request(valid_body());
    request.headers.emplace("X-Forwarded-For",
                            "  203.0.113.9 , 10.1.1.1 , 10.2.2.2 ");
    EXPECT_EQ(fam::rate_limit_key(request, config_), "203.0.113.9");
}

TEST_F(HandlersTest, TrustedButEmptyForwardedForFallsBackToThePeer)
{
    config_.trustProxy = true;
    auto request = launch_request(valid_body());
    request.headers.emplace("X-Forwarded-For", "   ");
    EXPECT_EQ(fam::rate_limit_key(request, config_), "10.0.0.1");
}

// The backend lower-cases, title-cases or passes headers through as it
// pleases; a swap must not change which header a handler finds.
TEST_F(HandlersTest, HeaderLookupIsCaseInsensitive)
{
    config_.trustProxy = true;
    auto request = launch_request(valid_body());
    request.headers.emplace("x-forwarded-for", "203.0.113.9");
    EXPECT_EQ(fam::rate_limit_key(request, config_), "203.0.113.9");
}

// ─── GET /v1/stats ────────────────────────────────────────────────────

namespace {

fam::http::Request stats_request(const std::string& authorization)
{
    fam::http::Request request;
    request.method = fam::http::Method::Get;
    request.path = "/v1/stats";
    request.clientIp = "10.0.0.1";
    if (!authorization.empty()) {
        request.headers.emplace("Authorization", authorization);
    }
    return request;
}

} // namespace

TEST_F(HandlersTest, StatsIsNotFoundWhenNoTokenIsConfigured)
{
    config_.statsToken.clear();
    const auto response = fam::handle_stats(stats_request("Bearer anything"),
                                            deps());
    EXPECT_EQ(response.status, 404);
}

TEST_F(HandlersTest, StatsRejectsEveryWayOfGettingTheTokenWrong)
{
    for (const std::string authorization : {
             "",
             "Bearer",
             "Bearer ",
             "Bearer wrong-token",
             "Bearer test-token-with-more",
             "Bearer test-toke",
             "bearer test-token",
             "Basic test-token",
             "test-token",
         }) {
        const auto response = fam::handle_stats(stats_request(authorization),
                                                deps());
        EXPECT_EQ(response.status, 401)
            << "authorization: [" << authorization << "]";
    }
}

TEST_F(HandlersTest, StatsReturnsTheAggregateCountsWithTheRightToken)
{
    ASSERT_EQ(fam::handle_launch(launch_request(valid_body()), deps()).status,
              204);

    const auto response = fam::handle_stats(stats_request("Bearer test-token"),
                                            deps());
    ASSERT_EQ(response.status, 200);
    const auto body = nlohmann::json::parse(response.body, nullptr, false);
    ASSERT_FALSE(body.is_discarded());
    EXPECT_EQ(body.value("total_installs", -1), 1);
    EXPECT_EQ(body.value("total_reports", -1), 1);
    EXPECT_TRUE(body.contains("active_installs_30d"));
    ASSERT_TRUE(body.contains("installs_by_current_version"));
    ASSERT_TRUE(body["installs_by_current_version"].is_array());
    ASSERT_EQ(body["installs_by_current_version"].size(), 1U);
    EXPECT_EQ(body["installs_by_current_version"][0].value("version",
                                                           std::string{}),
              "0.0.17");
    ASSERT_TRUE(body.contains("daily"));
    EXPECT_TRUE(body["daily"].is_array());

    // Not even the hash is served, let alone an id: /v1/stats is
    // aggregate-only by construction.
    EXPECT_EQ(response.body.find(kValidId), std::string::npos);
    EXPECT_EQ(response.body.find(db_->salt()), std::string::npos);
    EXPECT_EQ(response.body.find("id_hash"), std::string::npos);
}

// ─── GET /healthz ─────────────────────────────────────────────────────

TEST_F(HandlersTest, HealthReportsTheLinkedBackend)
{
    const auto response = fam::handle_health(stats_request(""));
    EXPECT_EQ(response.status, 200);
    const auto body = nlohmann::json::parse(response.body, nullptr, false);
    ASSERT_FALSE(body.is_discarded());
    EXPECT_EQ(body.value("status", std::string{}), "ok");
    // Whatever backend is linked - "fake" here, "crow" in the binary.
    // The handler never names one itself.
    EXPECT_EQ(body.value("backend", std::string{}),
              std::string(fam::http::backend_name()));
}

// ─── the validators, directly ─────────────────────────────────────────

TEST(InstallIdValidationTest, AcceptsOnlyCanonicalLowercaseUuids)
{
    EXPECT_TRUE(
        fam::is_valid_install_id("0842050c-1917-462a-b2e5-9fbcdb75cebb"));
    EXPECT_TRUE(
        fam::is_valid_install_id("00000000-0000-0000-0000-000000000000"));

    EXPECT_FALSE(fam::is_valid_install_id(""));
    EXPECT_FALSE(
        fam::is_valid_install_id("0842050C-1917-462a-b2e5-9fbcdb75cebb"));
    EXPECT_FALSE(
        fam::is_valid_install_id("{0842050c-1917-462a-b2e5-9fbcdb75cebb}"));
    EXPECT_FALSE(fam::is_valid_install_id("0842050c19174 62ab2e5"));
    // Right length, dashes in the wrong places.
    EXPECT_FALSE(
        fam::is_valid_install_id("0842050c1-917-462a-b2e5-9fbcdb75cebb"));
    // Right length and shape, but 'g' is not hex.
    EXPECT_FALSE(
        fam::is_valid_install_id("g842050c-1917-462a-b2e5-9fbcdb75cebb"));
    // Trailing content past the UUID.
    EXPECT_FALSE(
        fam::is_valid_install_id("0842050c-1917-462a-b2e5-9fbcdb75cebbx"));
}

TEST(VersionValidationTest, AcceptsVersionStringsAndRejectsEverythingElse)
{
    EXPECT_TRUE(fam::is_valid_version("0.0.17"));
    EXPECT_TRUE(fam::is_valid_version("1.2.3-rc.1+build_4"));

    EXPECT_FALSE(fam::is_valid_version(""));
    EXPECT_FALSE(fam::is_valid_version(std::string(33, '1')));
    EXPECT_FALSE(fam::is_valid_version("0.0.17 "));
    EXPECT_FALSE(fam::is_valid_version("0.0.17; DROP TABLE installs"));
    EXPECT_FALSE(fam::is_valid_version("<script>"));
    EXPECT_FALSE(fam::is_valid_version(std::string("0.0\0.17", 7)));
}

// ─── the new-install budget, through the handler ───────────────────────

namespace {

fam::http::Request launch_from(const std::string& clientIp,
                               const std::string& installId)
{
    fam::http::Request request;
    request.method = fam::http::Method::Post;
    request.path = "/v1/launch";
    request.clientIp = clientIp;
    request.body = std::string(R"({"schema":1,"install_id":")") + installId
                   + R"(","version":"0.0.17"})";
    return request;
}

// Distinct, syntactically valid ids, as an inflation attempt would use.
std::string nth_id(int n)
{
    char buffer[40] = {};
    (void) std::snprintf(buffer,
                         sizeof(buffer),
                         "0842050c-1917-462a-b2e5-%012x",
                         static_cast<unsigned>(n));
    return buffer;
}

} // namespace

// The attack this exists for: one machine posting a stream of invented
// UUIDs. Each accepted one is a row that lives forever and a count a
// stranger chose. The answer stays 204 - a different status would tell
// whoever is probing exactly where the cap sits.
TEST_F(HandlersTest, OneNetworkCannotMintUnlimitedInstalls)
{
    budget_ = std::make_unique<fam::NetBudget>(3, 64);

    for (int i = 0; i < 20; ++i) {
        const auto response
            = fam::handle_launch(launch_from("203.0.113.9", nth_id(i)), deps());
        EXPECT_EQ(response.status, 204) << "report " << i;
    }

    std::string error;
    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 3);
    // Every launch was still counted, so the refusals are visible as
    // launches far ahead of installs.
    ASSERT_EQ(stats->recentDays.size(), 1U);
    EXPECT_EQ(stats->recentDays[0].launches, 20);
    EXPECT_EQ(stats->recentDays[0].newInstalls, 3);
}

// A /64 gives one machine more addresses than it could ever use, so the
// budget has to be per network, not per address.
TEST_F(HandlersTest, ChangingTheAddressWithinTheNetworkDoesNotRenewTheBudget)
{
    budget_ = std::make_unique<fam::NetBudget>(2, 64);

    for (int i = 0; i < 10; ++i) {
        const std::string ip = "203.0.113." + std::to_string(i + 1);
        ASSERT_EQ(fam::handle_launch(launch_from(ip, nth_id(i)), deps()).status,
                  204);
    }

    std::string error;
    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 2);
}

TEST_F(HandlersTest, ADifferentNetworkHasItsOwnBudget)
{
    budget_ = std::make_unique<fam::NetBudget>(1, 64);

    ASSERT_EQ(fam::handle_launch(launch_from("203.0.113.9", nth_id(1)), deps())
                  .status,
              204);
    ASSERT_EQ(fam::handle_launch(launch_from("203.0.113.9", nth_id(2)), deps())
                  .status,
              204);
    // Another /24 is a different person as far as this can tell.
    ASSERT_EQ(fam::handle_launch(launch_from("198.51.100.4", nth_id(3)), deps())
                  .status,
              204);

    std::string error;
    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 2);
}

// An existing install reporting again costs no row, so an exhausted
// budget must not stop it - otherwise a busy office network would lose
// its own returning machines.
TEST_F(HandlersTest, ReturningInstallsKeepWorkingAfterTheBudgetIsSpent)
{
    budget_ = std::make_unique<fam::NetBudget>(1, 64);

    const std::string first = nth_id(1);
    ASSERT_EQ(fam::handle_launch(launch_from("203.0.113.9", first), deps())
                  .status,
              204);
    ASSERT_EQ(fam::handle_launch(launch_from("203.0.113.9", nth_id(2)), deps())
                  .status,
              204);
    ASSERT_EQ(fam::handle_launch(launch_from("203.0.113.9", first), deps())
                  .status,
              204);

    std::string error;
    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 1);
    EXPECT_EQ(stats->totalLaunches, 2);
}

// The backstop that survives a restart, unlike the per-network budget.
TEST_F(HandlersTest, ThePerDayCeilingAppliesAcrossAllNetworks)
{
    config_.maxNewInstallsPerDay = 2;

    for (int i = 0; i < 6; ++i) {
        const std::string ip = "10." + std::to_string(i) + ".0.1";
        ASSERT_EQ(fam::handle_launch(launch_from(ip, nth_id(i)), deps()).status,
                  204);
    }

    std::string error;
    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 2);
}

TEST_F(HandlersTest, StatsReportsHowManyNetworksTheBudgetIsTracking)
{
    budget_ = std::make_unique<fam::NetBudget>(10, 64);
    ASSERT_EQ(fam::handle_launch(launch_from("203.0.113.9", nth_id(1)), deps())
                  .status,
              204);

    const auto response = fam::handle_stats(stats_request("Bearer test-token"),
                                            deps());
    ASSERT_EQ(response.status, 200);
    const auto body = nlohmann::json::parse(response.body, nullptr, false);
    ASSERT_FALSE(body.is_discarded());
    EXPECT_EQ(body.value("tracked_networks", -1), 1);
    // The prefix itself is never served - only how many there are.
    EXPECT_EQ(response.body.find("203.0.113"), std::string::npos);
}

// ─── GET /v1/public ───────────────────────────────────────────────────

// No token, and - the reason this endpoint exists at all - usable from
// a browser: a page cannot send an Authorization header without turning
// the request into a CORS preflight the server has no route for.
TEST_F(PublicHandlersTest, NeedsNoTokenAndCarriesNoOperationalFields)
{
    config_.statsToken.clear();
    ASSERT_EQ(fam::handle_launch(launch_request(valid_body()), deps()).status,
              204);

    const auto response = fam::handle_public(public_request(), publicDeps());
    ASSERT_EQ(response.status, 200);
    EXPECT_EQ(response.contentType, "application/json; charset=utf-8");
    EXPECT_EQ(header_of(response, "Access-Control-Allow-Origin"), "*");
    EXPECT_EQ(header_of(response, "X-Content-Type-Options"), "nosniff");
    EXPECT_FALSE(header_of(response, "ETag").empty());
    EXPECT_NE(header_of(response, "Cache-Control").find("max-age="),
              std::string::npos);

    const auto body = nlohmann::json::parse(response.body);
    EXPECT_EQ(body["schema"], 2);
    EXPECT_EQ(body["total_installs"], 1);
    EXPECT_EQ(body["total_reports"], 1);
    ASSERT_TRUE(body["installs_by_current_version"].is_array());
    EXPECT_EQ(body["installs_by_current_version"][0]["version"], "0.0.17");
    ASSERT_TRUE(body["daily"].is_array());
    EXPECT_EQ(body["daily"][0]["reporting_days"], 1);
    // tracked_networks says something about the server, not about the
    // application, and belongs to the token-protected endpoint only.
    EXPECT_FALSE(body.contains("tracked_networks"));
}

TEST_F(PublicHandlersTest, StatsKeepsTheOperationalFieldAndGetsNoCors)
{
    const auto request = stats_request("Bearer test-token");
    const auto response = fam::handle_stats(request, deps());
    ASSERT_EQ(response.status, 200);
    const auto body = nlohmann::json::parse(response.body);
    EXPECT_TRUE(body.contains("tracked_networks"));
    // A cached or cross-origin-readable copy of privileged output is
    // still privileged output.
    EXPECT_TRUE(header_of(response, "Access-Control-Allow-Origin").empty());
    EXPECT_TRUE(header_of(response, "Cache-Control").empty());
}

// A caller that already has these exact figures gets no body, and still
// learns how long the copy it just revalidated stays good.
TEST_F(PublicHandlersTest, AMatchingEtagIsAnsweredWith304)
{
    const auto first = fam::handle_public(public_request(), publicDeps());
    ASSERT_EQ(first.status, 200);
    const std::string etag = header_of(first, "ETag");

    auto request = public_request();
    request.headers.emplace("If-None-Match", etag);
    const auto second = fam::handle_public(request, publicDeps());
    EXPECT_EQ(second.status, 304);
    EXPECT_TRUE(second.body.empty());
    EXPECT_EQ(header_of(second, "ETag"), etag);
    EXPECT_FALSE(header_of(second, "Cache-Control").empty());
    // Without this a browser discards the revalidated response.
    EXPECT_EQ(header_of(second, "Access-Control-Allow-Origin"), "*");

    auto stale = public_request();
    stale.headers.emplace("If-None-Match", "\"0000000000000000\"");
    EXPECT_EQ(fam::handle_public(stale, publicDeps()).status, 200);
}

TEST_F(PublicHandlersTest, TheEtagChangesWhenTheNumbersDo)
{
    const std::string before
        = header_of(fam::handle_public(public_request(), publicDeps()), "ETag");

    ASSERT_EQ(fam::handle_launch(launch_request(valid_body()), deps()).status,
              204);

    const std::string after
        = header_of(fam::handle_public(public_request(), publicDeps()), "ETag");
    EXPECT_NE(before, after);
}

TEST_F(PublicHandlersTest, IsRateLimited)
{
    limiter_ = std::make_unique<fam::RateLimiter>(1, 64);
    EXPECT_EQ(fam::handle_public(public_request(), publicDeps()).status, 200);
    EXPECT_EQ(fam::handle_public(public_request(), publicDeps()).status, 429);
}

TEST_F(PublicHandlersTest, AnEmptyDatabaseIsZeroesNotAnError)
{
    const auto response = fam::handle_public(public_request(), publicDeps());
    ASSERT_EQ(response.status, 200);
    const auto body = nlohmann::json::parse(response.body);
    EXPECT_EQ(body["total_installs"], 0);
    EXPECT_EQ(body["total_reports"], 0);
    EXPECT_TRUE(body["daily"].empty());
    EXPECT_TRUE(body["installs_by_current_version"].empty());
}
