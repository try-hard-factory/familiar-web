#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace fam {

struct Config
{
    // Loopback by default, not 0.0.0.0: in production a reverse proxy
    // terminates TLS in front of this, and a server that binds every
    // interface the moment it starts is one misconfigured firewall away
    // from being public in plaintext. Override explicitly with --addr.
    std::string address = "127.0.0.1";
    std::uint16_t port = 8099;
    std::string dbPath = "familiar-telemetry.db";

    // Empty disables /v1/stats entirely. Read from the environment
    // (FAMILIAR_TELEMETRY_STATS_TOKEN) rather than argv, so it does not
    // sit in `ps` output for every user on the box.
    std::string statsToken;

    unsigned threads = 2;

    // Per-IP cap. Generous on purpose: a client reports at most once a
    // day, so anything near this is either a NAT with many users behind
    // it or someone inflating the numbers.
    unsigned rateLimitPerMinute = 30;

    // Largest request body accepted, in bytes. The real payload is well
    // under 200 bytes.
    std::size_t maxBodyBytes = 2048;

    // How many NEW installs one network (/24 or /48, see netmask.h) may
    // create per day; 0 disables the budget. Generous next to real use -
    // a household reports once a day from one or two installs - and
    // still a ceiling on how far a stranger can inflate the count. Kept
    // in memory only; see NetBudget for why.
    unsigned maxNewInstallsPerNetworkPerDay = 50;

    // Ceiling on new installs across all networks per day; 0 disables
    // it. The backstop for the above, since a restart hands out fresh
    // per-network budgets and a large enough set of source networks
    // never hits one. Checked against the daily table, so nothing about
    // the sender is stored to enforce it.
    std::int64_t maxNewInstallsPerDay = 20000;

    // Per-IP cap for GET /v1/public, counted in its own limiter.
    // Higher than the reporting limit because a browser is a different
    // kind of caller: people looking at the figures must not be able to
    // spend the budget that keeps reports being accepted.
    //
    // Behind a reverse proxy WITHOUT --trust-proxy every request
    // arrives from the proxy's address, so this becomes one shared
    // bucket for the whole internet - which is a reason to pass
    // --trust-proxy there, not a reason to raise this.
    unsigned publicRateLimitPerMinute = 120;

    // How long one answer from /v1/public is reused, and the max-age
    // sent with it. Five minutes is what makes the database read once
    // per window regardless of how many people are looking; 0 queries
    // on every request, which is only useful while developing.
    unsigned publicCacheSeconds = 300;

    // Set by --trust-proxy. Only then is X-Forwarded-For used for the
    // rate-limit key - trusting that header unconditionally lets any
    // client pick its own bucket and makes rate limiting decorative.
    bool trustProxy = false;
};

struct ConfigResult
{
    std::optional<Config> config;
    // Set when parsing failed, or when --help was asked for (in which
    // case `helpRequested` is true and this holds the usage text).
    std::string message;
    bool helpRequested = false;
};

ConfigResult parse_config(int argc, char** argv);

std::string usage_text();

} // namespace fam
