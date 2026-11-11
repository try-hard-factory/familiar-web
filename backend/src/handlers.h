#pragma once

#include "cache.h"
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

// The one endpoint anyone may call for the figures. Deliberately NOT
// part of Deps above: it needs a response cache and the launch endpoint
// does not, and it is limited by its own RateLimiter instance so that
// a page reloading the figures cannot spend the budget that keeps the
// reporting endpoint answering.
struct PublicDeps
{
    Db& db;
    RateLimiter& rateLimiter;
    ResponseCache& cache;
    const Config& config;
};

http::Response handle_launch(const http::Request& request, Deps deps);
http::Response handle_stats(const http::Request& request, Deps deps);
http::Response handle_health(const http::Request& request);
// GET /v1/public - the same aggregate as /v1/stats minus the
// operational counter, with no token and with CORS open.
//
// Why this exists rather than letting a page call /v1/stats with a
// token: a public page runs in the visitor's browser, so any token in
// it is published with it - and a request carrying an Authorization
// header is not a CORS "simple request", so it would also need an
// OPTIONS route and CORS headers ON the token-protected endpoint. That
// is strictly more exposure than serving the public figures publicly.
//
// Answers 304 to a matching If-None-Match.
http::Response handle_public(const http::Request& request, PublicDeps deps);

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
