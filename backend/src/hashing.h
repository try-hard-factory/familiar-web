#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace fam {

// Lowercase hex SHA-256 of `data`.
std::string sha256_hex(std::string_view data);

// The identifier actually stored. The client's install id never reaches
// the database: it is hashed with a per-deployment salt first, so a copy
// of the .db file cannot be correlated back to the ids clients hold, and
// a leaked database is not a list of install ids.
//
// The salt is generated once on first run and kept in the database's own
// meta table (see Db::open) - losing it means every install looks new,
// so it is part of the backup set, not a throwaway.
std::string install_id_hash(std::string_view salt, std::string_view installId);

// Cryptographically strong random bytes as lowercase hex, for the salt
// and the stats token. nullopt when the system RNG fails, which must be
// treated as fatal rather than silently falling back to something weaker.
std::optional<std::string> random_hex(std::size_t bytes);

// Length-independent comparison, for the stats token. A plain == leaks
// how many leading characters were right through its timing.
bool constant_time_equals(std::string_view lhs, std::string_view rhs);

} // namespace fam
