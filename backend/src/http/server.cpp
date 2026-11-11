#include "http/server.h"

#include <algorithm>
#include <cctype>
#include <utility>

namespace fam::http {

namespace {

constexpr std::string_view kJsonContentType = "application/json; charset=utf-8";
constexpr std::string_view kTextContentType = "text/plain; charset=utf-8";

char lower(char c)
{
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

std::string escape_json_string(std::string_view in)
{
    std::string out;
    out.reserve(in.size() + 2);
    for (const char c : in) {
        switch (c) {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            if (static_cast<unsigned char>(c) < 0x20) {
                // Control characters have to be \u-escaped to stay valid
                // JSON; this path should not trigger, since the only
                // strings reaching error() are our own literals.
                static constexpr char kHex[] = "0123456789abcdef";
                out += "\\u00";
                out += kHex[(static_cast<unsigned char>(c) >> 4) & 0xF];
                out += kHex[static_cast<unsigned char>(c) & 0xF];
            } else {
                out += c;
            }
            break;
        }
    }
    return out;
}

} // namespace

std::string_view method_name(Method method)
{
    switch (method) {
    case Method::Get:
        return "GET";
    case Method::Post:
        return "POST";
    }
    return "?";
}

bool CaseInsensitiveLess::operator()(std::string_view lhs,
                                     std::string_view rhs) const
{
    return std::lexicographical_compare(lhs.begin(),
                                        lhs.end(),
                                        rhs.begin(),
                                        rhs.end(),
                                        [](char a, char b) {
                                            return lower(a) < lower(b);
                                        });
}

std::string Request::header(std::string_view name) const
{
    const auto it = headers.find(name);
    return it == headers.end() ? std::string{} : it->second;
}

std::string Request::query_param(std::string_view name) const
{
    const auto it = query.find(name);
    return it == query.end() ? std::string{} : it->second;
}

Response Response::json(int status, std::string body)
{
    return Response{status, std::string(kJsonContentType), std::move(body), {}};
}

Response Response::empty(int status)
{
    return Response{status, std::string{}, std::string{}, {}};
}

Response Response::text(int status, std::string body)
{
    return Response{status, std::string(kTextContentType), std::move(body), {}};
}

Response& Response::with(std::string name, std::string value)
{
    // insert_or_assign, not emplace: setting the same header twice is a
    // caller deciding on a value, not a caller adding a second one, and
    // emplace would silently keep the first.
    headers.insert_or_assign(std::move(name), std::move(value));
    return *this;
}

Response Response::error(int status, std::string_view message)
{
    return json(status, "{\"error\":\"" + escape_json_string(message) + "\"}");
}

} // namespace fam::http
