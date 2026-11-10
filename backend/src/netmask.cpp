#include "netmask.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#endif

namespace fam {

namespace {

constexpr int kIpv4PrefixBytes = 3; // /24
constexpr int kIpv6PrefixBytes = 6; // /48

// inet_pton rather than splitting on ':' - IPv6 text has a compressed
// form ("2001:db8::1"), so "the first three groups" is not a textual
// operation at all. Letting the system parser produce the 16 bytes and
// taking the first six is the only version of this that is right for
// every spelling of an address.
bool parse_v4(const std::string& text, std::array<unsigned char, 4>& out)
{
    in_addr addr{};
    if (inet_pton(AF_INET, text.c_str(), &addr) != 1) {
        return false;
    }
    std::memcpy(out.data(), &addr, out.size());
    return true;
}

bool parse_v6(const std::string& text, std::array<unsigned char, 16>& out)
{
    in6_addr addr{};
    if (inet_pton(AF_INET6, text.c_str(), &addr) != 1) {
        return false;
    }
    std::memcpy(out.data(), &addr, out.size());
    return true;
}

// ::ffff:a.b.c.d - an IPv4 address carried in an IPv6 socket, which is
// what a dual-stack listener reports for IPv4 clients. Bucketing it as
// IPv6 would give every IPv4 client its own /48 and defeat the budget.
bool is_v4_mapped(const std::array<unsigned char, 16>& bytes)
{
    static constexpr std::array<unsigned char, 12> kPrefix
        = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF};
    return std::memcmp(bytes.data(), kPrefix.data(), kPrefix.size()) == 0;
}

std::string format_v4_prefix(const unsigned char* bytes)
{
    std::array<char, 32> buffer{};
    (void) std::snprintf(buffer.data(),
                         buffer.size(),
                         "%u.%u.%u.0/24",
                         static_cast<unsigned>(bytes[0]),
                         static_cast<unsigned>(bytes[1]),
                         static_cast<unsigned>(bytes[2]));
    return buffer.data();
}

} // namespace

std::string network_prefix(std::string_view address)
{
    const std::string text(address);
    if (text.empty()) {
        return text;
    }

    std::array<unsigned char, 4> v4{};
    if (parse_v4(text, v4)) {
        static_assert(kIpv4PrefixBytes <= 4);
        return format_v4_prefix(v4.data());
    }

    std::array<unsigned char, 16> v6{};
    if (parse_v6(text, v6)) {
        if (is_v4_mapped(v6)) {
            return format_v4_prefix(v6.data() + 12);
        }
        std::array<char, 64> buffer{};
        static_assert(kIpv6PrefixBytes == 6);
        (void) std::snprintf(buffer.data(),
                             buffer.size(),
                             "%x:%x:%x::/48",
                             (static_cast<unsigned>(v6[0]) << 8)
                                 | static_cast<unsigned>(v6[1]),
                             (static_cast<unsigned>(v6[2]) << 8)
                                 | static_cast<unsigned>(v6[3]),
                             (static_cast<unsigned>(v6[4]) << 8)
                                 | static_cast<unsigned>(v6[5]));
        return buffer.data();
    }

    return text;
}

} // namespace fam
