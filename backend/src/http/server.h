#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>

// The seam that keeps the HTTP library replaceable.
//
// Nothing above this header may include a backend header. handlers.cpp,
// db.cpp and main.cpp see only the types below, so swapping Crow for
// something else means writing one more .cpp that implements
// make_server() and adding it to CMakeLists.txt's backend branch -
// handler code does not change.
//
// Two rules keep that true, and both are easy to break by accident:
//  - no backend type appears in any signature here (that is also why
//    JSON is nlohmann rather than crow::json, which would otherwise show
//    up in every handler);
//  - the backend adapter does the translating, so anything a handler
//    needs from the request has to exist as a plain field below.
namespace fam::http {

enum class Method : std::uint8_t { Get, Post };

std::string_view method_name(Method method);

// Case-insensitive comparator so header lookups work regardless of how
// the backend cased them on the wire.
struct CaseInsensitiveLess
{
    using is_transparent = void;
    bool operator()(std::string_view lhs, std::string_view rhs) const;
};

using HeaderMap = std::map<std::string, std::string, CaseInsensitiveLess>;
using QueryMap = std::map<std::string, std::string, std::less<>>;

struct Request
{
    Method method = Method::Get;
    std::string path;
    std::string body;
    // Peer address as the backend saw it. Used only for rate limiting
    // and never stored - see RateLimiter and db.h's own note.
    std::string clientIp;
    HeaderMap headers;
    QueryMap query;

    [[nodiscard]] std::string header(std::string_view name) const;
    [[nodiscard]] std::string query_param(std::string_view name) const;
};

struct Response
{
    int status = 200;
    std::string contentType;
    std::string body;
    // Anything beyond Content-Type: Cache-Control, ETag and the CORS
    // header on the public endpoint. A map rather than named fields
    // because the backend adapter writes it out blindly - adding a
    // header must not mean touching this seam again. Content-Type stays
    // its own field: every response has one or deliberately has none
    // (204), which is not true of anything in here.
    HeaderMap headers;

    static Response json(int status, std::string body);
    // 204 and friends: no body, and deliberately no content type either.
    static Response empty(int status);
    static Response text(int status, std::string body);
    // Small JSON error envelope, so every failure path answers in the
    // same shape instead of each handler inventing one.
    static Response error(int status, std::string_view message);

    // Chainable so a handler can finish in one expression:
    //   return Response::json(200, body).with("ETag", tag);
    Response& with(std::string name, std::string value);
};

using Handler = std::function<Response(const Request&)>;

class Server
{
public:
    Server() = default;
    virtual ~Server() = default;

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;
    Server(Server&&) = delete;
    Server& operator=(Server&&) = delete;

    virtual void route(Method method, std::string path, Handler handler) = 0;

    // Blocks until stop(). Returns false when the address cannot be
    // bound, rather than throwing out of the backend.
    virtual bool run(const std::string& address, std::uint16_t port) = 0;

    // Safe to call from a signal handler's thread or another thread.
    virtual void stop() = 0;
};

// Implemented by exactly one backend translation unit; which one is
// decided at link time by CMakeLists.txt's TELEMETRY_HTTP_BACKEND.
std::unique_ptr<Server> make_server(unsigned threads);

// Name of the compiled-in backend, for the startup log and /healthz.
std::string_view backend_name();

} // namespace fam::http
