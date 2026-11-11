#include "cache.h"
#include "config.h"
#include "db.h"
#include "handlers.h"
#include "http/server.h"
#include "netbudget.h"
#include "ratelimit.h"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <memory>
#include <string>

namespace {

// Written from a signal handler, so it has to be a lock-free atomic and
// nothing else: the handler may only touch async-signal-safe things.
// The actual shutdown happens on the main thread, which polls this.
std::atomic<fam::http::Server*> gServer{nullptr};
std::atomic_flag gStopping = ATOMIC_FLAG_INIT;

extern "C" void on_signal(int /*signal*/)
{
    if (gStopping.test_and_set()) {
        return;
    }
    if (fam::http::Server* server = gServer.load()) {
        // Crow's stop() is documented as callable from another context
        // and only sets a flag plus closes the acceptor. Kept minimal
        // on purpose - no logging from in here.
        server->stop();
    }
}

void install_signal_handlers()
{
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);
#ifndef _WIN32
    // Otherwise a client disconnecting mid-write kills the process.
    std::signal(SIGPIPE, SIG_IGN);
#endif
}

} // namespace

int main(int argc, char** argv)
{
    const fam::ConfigResult parsed = fam::parse_config(argc, argv);
    if (parsed.helpRequested) {
        std::fputs(parsed.message.c_str(), stdout);
        return 0;
    }
    if (!parsed.config) {
        std::fprintf(stderr, "%s\n\n", parsed.message.c_str());
        std::fputs(fam::usage_text().c_str(), stderr);
        return 2;
    }
    const fam::Config config = *parsed.config;

    std::string error;
    const std::unique_ptr<fam::Db> db = fam::Db::open(config.dbPath, error);
    if (!db) {
        std::fprintf(stderr, "database: %s\n", error.c_str());
        return 1;
    }

    // 100k tracked addresses is roughly 10 MB of map, which bounds the
    // memory a flood can cost while being far above any real load here.
    fam::RateLimiter rateLimiter(config.rateLimitPerMinute, 100000);

    // Same bound and the same reasoning as the rate limiter's: a flood
    // of distinct prefixes must cost memory, not unbounded memory.
    fam::NetBudget netBudget(config.maxNewInstallsPerNetworkPerDay, 100000);

    const std::unique_ptr<fam::http::Server> server = fam::http::make_server(
        config.threads);

    // The public endpoint gets its own limiter and its own cache: a
    // page reloading the figures must not be able to spend the budget
    // that keeps POST /v1/launch answering.
    fam::RateLimiter publicLimiter(config.publicRateLimitPerMinute, 100000);
    fam::ResponseCache publicCache(
        std::chrono::seconds(config.publicCacheSeconds));

    const fam::Deps deps{*db, rateLimiter, netBudget, config};
    const fam::PublicDeps publicDeps{*db, publicLimiter, publicCache, config};

    server->route(fam::http::Method::Post,
                  "/v1/launch",
                  [deps](const fam::http::Request& request) {
                      return fam::handle_launch(request, deps);
                  });

    server->route(fam::http::Method::Get,
                  "/healthz",
                  [](const fam::http::Request& request) {
                      return fam::handle_health(request);
                  });

    server->route(fam::http::Method::Get,
                  "/v1/public",
                  [publicDeps](const fam::http::Request& request) {
                      return fam::handle_public(request, publicDeps);
                  });

    if (config.statsToken.empty()) {
        std::fputs("stats: FAMILIAR_TELEMETRY_STATS_TOKEN unset, "
                   "/v1/stats not served\n",
                   stdout);
    } else {
        // Routed only when a token exists, so an unset token cannot
        // leave the endpoint reachable through some later refactor.
        server->route(fam::http::Method::Get,
                      "/v1/stats",
                      [deps](const fam::http::Request& request) {
                          return fam::handle_stats(request, deps);
                      });
    }

    gServer.store(server.get());
    install_signal_handlers();

    std::fprintf(stdout,
                 "familiar-telemetry: %s backend, listening on %s:%u, db %s\n",
                 std::string(fam::http::backend_name()).c_str(),
                 config.address.c_str(),
                 static_cast<unsigned>(config.port),
                 config.dbPath.c_str());
    std::fflush(stdout);

    const bool ok = server->run(config.address, config.port);

    gServer.store(nullptr);
    std::fputs("familiar-telemetry: stopped\n", stdout);
    return ok ? 0 : 1;
}
