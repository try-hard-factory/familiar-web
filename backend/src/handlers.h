#pragma once

#include "http/server.h"

#include <string>
#include <string_view>

namespace fam {

class Db;
class NetBudget;
class RateLimiter;
struct Config;

// Handlers are plain functions of (request, dependencies) -> response,
// with no HTTP backend type anywhere in sight. That is what makes them
// testable without starting a server, and what keeps the backend
// swappable (see http/server.h).
struct Deps
{
    Db& db;
    RateLimiter& rateLimiter;
    // Caps how many new installs one network may create per day. Not
    // part of the rate limiter: that one bounds requests, this one
    // bounds rows and therefore how far the published numbers can be
    // moved by a stranger. See netbudget.h.
    NetBudget& netBudget;
    const Config& config;
};

http::Response handle_launch(const http::Request& request, Deps deps);
http::Response handle_stats(const http::Request& request, Deps deps);
http::Response handle_health(const http::Request& request);

// Exposed for testing, and because getting either wrong is how junk
// ends up in the database.
//
// An install id must be a canonical lowercase UUID; anything else is
// rejected rather than normalised, so a client bug shows up as a 400
// instead of as two rows for one machine.
bool is_valid_install_id(std::string_view value);
// A version is what the client's own build define holds: digits, dots,
// and the characters a pre-release or build suffix may use.
bool is_valid_version(std::string_view value);

// The address used as the rate-limit key. With Config::trustProxy it is
// the first X-Forwarded-For entry, otherwise the peer address - see
// Config::trustProxy for why that is not the default.
std::string rate_limit_key(const http::Request& request, const Config& config);

} // namespace fam
