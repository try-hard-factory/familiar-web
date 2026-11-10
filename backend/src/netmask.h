#pragma once

#include <string>
#include <string_view>

namespace fam {

// The network an address belongs to, as a canonical string: "/24" for
// IPv4, "/48" for IPv6.
//
// Why a network and not the address: a single machine can hold an entire
// IPv6 /64, so a per-address budget is no budget at all - one host can
// mint as many "clients" as it likes. A /48 is the smallest unit an
// ordinary customer is assigned, and a /24 the smallest routable IPv4
// block, so these are the coarsest keys that still separate unrelated
// users.
//
// The result is used only as an in-memory map key (see NetBudget) and
// never stored, logged or served. That is deliberate: a /24 still names
// 256 machines, which is far too narrow to keep on disk under a promise
// of not keeping IP addresses.
//
// An address that parses as neither family comes back unchanged, so an
// unexpected format still buckets per-client instead of collapsing every
// caller into one shared bucket.
std::string network_prefix(std::string_view address);

} // namespace fam
