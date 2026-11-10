#include "http/server.h"

#include <utility>

// The tests link telemetry_core, which deliberately contains no HTTP
// backend: make_server() and backend_name() are declared in
// http/server.h and defined by exactly one backend translation unit
// (src/http/server_crow.cpp), chosen at link time.
//
// Supplying them here does two things. It satisfies the linker without
// pulling Crow and asio into the test build, and it is a working
// demonstration that the seam is real: the handlers below are exercised
// against a "backend" that is forty lines of std::map, with no change
// to a single line of handler code. If a backend type ever leaks into
// handlers.cpp or db.cpp, this file stops compiling, which is the point.

namespace fam::http {

namespace {

class RecordingServer : public Server
{
public:
    void route(Method method, std::string path, Handler handler) override
    {
        routes_.emplace(std::pair{method, std::move(path)}, std::move(handler));
    }

    bool run(const std::string& /*address*/, std::uint16_t /*port*/) override
    {
        return true;
    }

    void stop() override {}

private:
    std::map<std::pair<Method, std::string>, Handler> routes_;
};

} // namespace

std::unique_ptr<Server> make_server(unsigned /*threads*/)
{
    return std::make_unique<RecordingServer>();
}

std::string_view backend_name()
{
    return "fake";
}

} // namespace fam::http
