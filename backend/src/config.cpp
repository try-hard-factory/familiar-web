#include "config.h"

#include <charconv>
#include <cstdlib>
#include <string_view>

namespace fam {

namespace {

constexpr std::string_view kStatsTokenEnv = "FAMILIAR_TELEMETRY_STATS_TOKEN";

std::optional<unsigned long> to_ulong(std::string_view text)
{
    unsigned long value = 0;
    const char* const begin = text.data();
    const char* const end = begin + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);
    if (ec != std::errc{} || ptr != end) {
        return std::nullopt;
    }
    return value;
}

// Returns false and fills `error` when the flag needs a value that is
// not there, which is otherwise an easy way to read past argv's end.
bool take_value(int argc,
                char** argv,
                int& i,
                std::string_view flag,
                std::string& out,
                std::string& error)
{
    if (i + 1 >= argc) {
        error = std::string(flag) + " needs a value";
        return false;
    }
    out = argv[++i];
    return true;
}

} // namespace

std::string usage_text()
{
    return
        R"(familiar-telemetry - counts unique installs and launches

Usage: familiar-telemetry [options]

  --addr <address>        interface to bind (default: 127.0.0.1)
  --port <port>           port to listen on (default: 8099)
  --db <path>             SQLite database file (default: familiar-telemetry.db)
  --threads <n>           request threads (default: 2)
  --rate-limit <n>        max requests per IP per minute (default: 30)
  --public-rate-limit <n> same, for GET /v1/public (default: 120)
  --cache-seconds <n>     how long one /v1/public answer is reused, and
                          the max-age sent with it (default: 300)
  --max-new-per-net <n>   max new installs per /24 or /48 per day, 0=off
                          (default: 50)
  --max-new-per-day <n>   max new installs per day in total, 0=off
                          (default: 20000)
  --trust-proxy           take the client IP from X-Forwarded-For
  -h, --help              print this and exit

Environment:
  FAMILIAR_TELEMETRY_STATS_TOKEN
                          enables GET /v1/stats, which requires this value
                          in an Authorization: Bearer <token> header.
                          Unset means /v1/stats is not routed at all.

Endpoints:
  POST /v1/launch         {"schema":1,"install_id":"<uuid>","version":"x.y.z"}
  GET  /v1/public         the same counts without the operational field,
                          no token, CORS open, cached
  GET  /v1/stats          aggregate counts (needs the token above)
  GET  /healthz           liveness
)";
}

ConfigResult parse_config(int argc, char** argv)
{
    Config config;
    std::string error;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        std::string value;

        if (arg == "-h" || arg == "--help") {
            return ConfigResult{std::nullopt, usage_text(), true};
        }

        if (arg == "--trust-proxy") {
            config.trustProxy = true;
            continue;
        }

        if (arg == "--addr") {
            if (!take_value(argc, argv, i, arg, value, error)) {
                return ConfigResult{std::nullopt, error, false};
            }
            config.address = value;
            continue;
        }

        if (arg == "--db") {
            if (!take_value(argc, argv, i, arg, value, error)) {
                return ConfigResult{std::nullopt, error, false};
            }
            config.dbPath = value;
            continue;
        }

        if (arg == "--port") {
            if (!take_value(argc, argv, i, arg, value, error)) {
                return ConfigResult{std::nullopt, error, false};
            }
            const auto parsed = to_ulong(value);
            if (!parsed || *parsed == 0 || *parsed > 65535) {
                return ConfigResult{std::nullopt,
                                    "--port must be 1..65535, got " + value,
                                    false};
            }
            config.port = static_cast<std::uint16_t>(*parsed);
            continue;
        }

        if (arg == "--threads") {
            if (!take_value(argc, argv, i, arg, value, error)) {
                return ConfigResult{std::nullopt, error, false};
            }
            const auto parsed = to_ulong(value);
            if (!parsed || *parsed == 0 || *parsed > 256) {
                return ConfigResult{std::nullopt,
                                    "--threads must be 1..256, got " + value,
                                    false};
            }
            config.threads = static_cast<unsigned>(*parsed);
            continue;
        }

        if (arg == "--max-new-per-net") {
            if (!take_value(argc, argv, i, arg, value, error)) {
                return ConfigResult{std::nullopt, error, false};
            }
            const auto parsed = to_ulong(value);
            if (!parsed || *parsed > 1000000) {
                return ConfigResult{std::nullopt,
                                    "--max-new-per-net must be 0..1000000, "
                                    "got "
                                        + value,
                                    false};
            }
            config.maxNewInstallsPerNetworkPerDay = static_cast<unsigned>(
                *parsed);
            continue;
        }

        if (arg == "--max-new-per-day") {
            if (!take_value(argc, argv, i, arg, value, error)) {
                return ConfigResult{std::nullopt, error, false};
            }
            const auto parsed = to_ulong(value);
            if (!parsed || *parsed > 100000000) {
                return ConfigResult{std::nullopt,
                                    "--max-new-per-day must be 0..100000000, "
                                    "got "
                                        + value,
                                    false};
            }
            config.maxNewInstallsPerDay = static_cast<std::int64_t>(*parsed);
            continue;
        }

        if (arg == "--rate-limit") {
            if (!take_value(argc, argv, i, arg, value, error)) {
                return ConfigResult{std::nullopt, error, false};
            }
            const auto parsed = to_ulong(value);
            if (!parsed || *parsed > 1000000) {
                return ConfigResult{std::nullopt,
                                    "--rate-limit must be 0..1000000, got "
                                        + value,
                                    false};
            }
            config.rateLimitPerMinute = static_cast<unsigned>(*parsed);
            continue;
        }

        if (arg == "--public-rate-limit") {
            if (!take_value(argc, argv, i, arg, value, error)) {
                return ConfigResult{std::nullopt, error, false};
            }
            const auto parsed = to_ulong(value);
            if (!parsed || *parsed > 1000000) {
                return ConfigResult{std::nullopt,
                                    "--public-rate-limit must be 0..1000000, "
                                    "got "
                                        + value,
                                    false};
            }
            config.publicRateLimitPerMinute = static_cast<unsigned>(*parsed);
            continue;
        }

        if (arg == "--cache-seconds") {
            if (!take_value(argc, argv, i, arg, value, error)) {
                return ConfigResult{std::nullopt, error, false};
            }
            const auto parsed = to_ulong(value);
            // A day is already far past useful; the bound is here so a
            // typo cannot pin a stale answer until the next restart.
            if (!parsed || *parsed > 86400) {
                return ConfigResult{std::nullopt,
                                    "--cache-seconds must be 0..86400, got "
                                        + value,
                                    false};
            }
            config.publicCacheSeconds = static_cast<unsigned>(*parsed);
            continue;
        }

        return ConfigResult{std::nullopt,
                            "unknown argument: " + std::string(arg),
                            false};
    }

    if (const char* token = std::getenv(std::string(kStatsTokenEnv).c_str());
        token != nullptr) {
        config.statsToken = token;
    }

    return ConfigResult{config, std::string{}, false};
}

} // namespace fam
