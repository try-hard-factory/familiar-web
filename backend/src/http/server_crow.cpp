// The only translation unit in this project that knows Crow exists.
//
// Everything it does is translate: crow::request -> fam::http::Request,
// fam::http::Response -> crow::response. If this file is replaced by a
// server_<other>.cpp implementing the same make_server(), nothing above
// http/server.h has to change.

#include "http/server.h"

#include <cstdio>
#include <deque>
#include <exception>
#include <string>
#include <utility>

#include <asio.hpp>
#include <crow/app.h>
#include <crow/common.h>
#include <crow/http_request.h>
#include <crow/http_response.h>
#include <crow/logging.h>

namespace fam::http {

namespace {

// Whether address:port can actually be listened on, checked before Crow
// is started at all.
//
// This exists because Crow gives no usable way to find out afterwards,
// all three of which were measured rather than assumed:
//  - run() does not throw on a failed bind. It logs "Failed to bind to
//    ... Address already in use", returns normally, and a try/catch
//    around it reports success - a second instance on a taken port
//    exited 0.
//  - wait_for_server_start() does not help either. app::run() calls
//    notify_server_start() BEFORE the acceptor is constructed (Crow's
//    app.h), and http_server::wait_for_start() leaves its wait loop on
//    startup_failed_ as well, returning cv_status::no_timeout for a
//    failed startup.
//  - run_async() plus "has run() returned yet" does not work: under
//    run_async the task completed ~200ms into a perfectly healthy
//    server, so that signal reports failure for every successful start.
//
// The bind itself happens in http_server's constructor (http_server.h),
// so by the time any of the above could be consulted the outcome is
// already decided. Checking first is deterministic instead.
//
// reuse_address(true) matches what Crow sets on its own acceptor
// (socket_acceptors.h's reuse_address_option), so a socket still in
// TIME_WAIT does not produce a false failure here that Crow itself
// would not have hit.
//
// There is a window between this check and Crow's own bind. Something
// could take the port inside it, and then Crow logs the failure and the
// process still exits 0. That is a far smaller hole than reporting
// success for every taken port, which is what happens without this.
bool can_bind(const std::string& address, std::uint16_t port, std::string& why)
{
    asio::error_code ec;
    const asio::ip::address parsed = asio::ip::make_address(address, ec);
    if (ec) {
        why = "not a valid address: " + ec.message();
        return false;
    }

    asio::io_context io;
    asio::ip::tcp::acceptor acceptor(io);
    const asio::ip::tcp::endpoint endpoint(parsed, port);

    acceptor.open(endpoint.protocol(), ec);
    if (ec) {
        why = ec.message();
        return false;
    }
    acceptor.set_option(asio::ip::tcp::acceptor::reuse_address(true), ec);
    if (ec) {
        why = ec.message();
        return false;
    }
    acceptor.bind(endpoint, ec);
    if (ec) {
        why = ec.message();
        return false;
    }
    acceptor.listen(asio::socket_base::max_listen_connections, ec);
    if (ec) {
        why = ec.message();
        return false;
    }
    return true;
}

crow::HTTPMethod to_crow_method(Method method)
{
    switch (method) {
    case Method::Get:
        return crow::HTTPMethod::Get;
    case Method::Post:
        return crow::HTTPMethod::Post;
    }
    return crow::HTTPMethod::Get;
}

Request to_request(const crow::request& in, Method method)
{
    Request out;
    out.method = method;
    out.path = in.url;
    out.body = in.body;
    out.clientIp = in.remote_ip_address;

    // crow::request::headers is an unordered_multimap; a repeated header
    // keeps its first value here, which is what every header this server
    // reads (Content-Type, the stats token) expects anyway.
    for (const auto& [name, value] : in.headers) {
        out.headers.emplace(name, value);
    }

    for (const auto& key : in.url_params.keys()) {
        if (const char* value = in.url_params.get(key); value != nullptr) {
            out.query.emplace(key, value);
        }
    }
    return out;
}

crow::response to_crow_response(const Response& in)
{
    crow::response out(in.status, in.body);
    if (!in.contentType.empty()) {
        out.set_header("Content-Type", in.contentType);
    }
    for (const auto& [name, value] : in.headers) {
        out.set_header(name, value);
    }
    // No Server header: the default advertises Crow and its version,
    // which is free reconnaissance for anyone scanning. Set after the
    // loop above on purpose - this one is not a handler's to override.
    out.set_header("Server", "familiar-telemetry");
    return out;
}

class CrowServer final : public Server
{
public:
    explicit CrowServer(unsigned threads)
        : threads_(threads == 0 ? 1 : threads)
    {
        // Crow installs handlers for SIGINT/SIGTERM by default and stops
        // itself from them. Cleared on purpose: shutdown belongs to
        // main(), which logs it and closes the database, and two parties
        // racing to stop the same app is how a half-written transaction
        // happens.
        app_.signal_clear();
        app_.loglevel(crow::LogLevel::Warning);
    }

    void route(Method method, std::string path, Handler handler) override
    {
        // The handler is stored in a deque that never reallocates its
        // elements, so the reference captured below stays valid for the
        // life of the app. Capturing `handler` by value into the lambda
        // would be simpler, but Crow's rule storage requires a
        // copy-constructible callable and Handler already is one - the
        // indirection is here only so the Method is available for the
        // Request conversion.
        auto& slot = handlers_.emplace_back(std::move(handler));
        app_.route_dynamic(std::move(path))
            .methods(to_crow_method(method))(
                [&slot, method](const crow::request& req) {
                    try {
                        return to_crow_response(slot(to_request(req, method)));
                    } catch (const std::exception& e) {
                        // A handler that throws must not take the whole
                        // process down, and must not leak the message to
                        // the client either.
                        std::fprintf(stderr, "handler threw: %s\n", e.what());
                        return to_crow_response(
                            Response::error(500, "internal error"));
                    } catch (...) {
                        std::fprintf(stderr, "handler threw\n");
                        return to_crow_response(
                            Response::error(500, "internal error"));
                    }
                });
    }

    bool run(const std::string& address, std::uint16_t port) override
    {
        std::string why;
        if (!can_bind(address, port, why)) {
            std::fprintf(stderr,
                         "could not serve on %s:%u: %s\n",
                         address.c_str(),
                         static_cast<unsigned>(port),
                         why.c_str());
            return false;
        }

        try {
            // Blocking run() on this thread, deliberately not
            // run_async() - see can_bind() above for what was measured
            // about every alternative.
            app_.bindaddr(address).port(port).concurrency(threads_).run();
        } catch (const std::exception& e) {
            std::fprintf(stderr,
                         "serving on %s:%u ended: %s\n",
                         address.c_str(),
                         static_cast<unsigned>(port),
                         e.what());
            return false;
        }
        return true;
    }

    void stop() override { app_.stop(); }

private:
    crow::SimpleApp app_;
    unsigned threads_;
    // std::deque, not vector: route() hands a reference to the stored
    // handler to the Crow lambda, and a vector would invalidate it on
    // the next route() call.
    std::deque<Handler> handlers_;
};

} // namespace

std::unique_ptr<Server> make_server(unsigned threads)
{
    return std::make_unique<CrowServer>(threads);
}

std::string_view backend_name()
{
    return "crow";
}

} // namespace fam::http
