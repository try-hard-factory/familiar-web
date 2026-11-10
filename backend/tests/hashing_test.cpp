#include "hashing.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <set>
#include <string>

namespace {

// Published SHA-256 vectors, re-checked against sha256sum before being
// written down here rather than quoted from memory.
constexpr char kEmptyDigest[]
    = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
constexpr char kAbcDigest[]
    = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";

bool is_lowercase_hex(const std::string& value)
{
    return std::all_of(value.begin(), value.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}

} // namespace

TEST(HashingTest, Sha256MatchesTheKnownVectors)
{
    EXPECT_EQ(fam::sha256_hex(""), kEmptyDigest);
    EXPECT_EQ(fam::sha256_hex("abc"), kAbcDigest);
}

TEST(HashingTest, Sha256IsLowercaseHexOfFixedLength)
{
    const std::string digest = fam::sha256_hex("whatever");
    EXPECT_EQ(digest.size(), 64U);
    EXPECT_TRUE(is_lowercase_hex(digest));
}

// What the privacy claim rests on: the id the client sends must not be
// recoverable from, or even present in, what gets stored.
TEST(HashingTest, InstallIdHashDoesNotContainTheId)
{
    const std::string id = "0842050c-1917-462a-b2e5-9fbcdb75cebb";
    const std::string hash = fam::install_id_hash("some-salt", id);
    EXPECT_EQ(hash.size(), 64U);
    EXPECT_EQ(hash.find(id), std::string::npos);
    EXPECT_EQ(hash.find("0842050c"), std::string::npos);
}

TEST(HashingTest, InstallIdHashIsStableForTheSameSaltAndDiffersAcrossSalts)
{
    const std::string id = "0842050c-1917-462a-b2e5-9fbcdb75cebb";
    EXPECT_EQ(fam::install_id_hash("salt-a", id),
              fam::install_id_hash("salt-a", id));
    // A stolen database is not a lookup table for another deployment's
    // ids, which is the reason the salt is per-deployment.
    EXPECT_NE(fam::install_id_hash("salt-a", id),
              fam::install_id_hash("salt-b", id));
}

// The separator in install_id_hash() exists for exactly this: neither
// the salt nor the id has a fixed length, so plain concatenation makes
// ("ab","cd") and ("a","bcd") the same input. Without the NUL, two
// different installs could collide into one row.
TEST(HashingTest, SaltAndIdAreSeparatedSoConcatenationsCannotCollide)
{
    EXPECT_NE(fam::install_id_hash("ab", "cd"),
              fam::install_id_hash("a", "bcd"));
}

TEST(HashingTest, RandomHexHasTheRequestedLengthAndDoesNotRepeat)
{
    std::set<std::string> seen;
    for (int i = 0; i < 16; ++i) {
        const auto value = fam::random_hex(16);
        ASSERT_TRUE(value.has_value());
        EXPECT_EQ(value->size(), 32U);
        EXPECT_TRUE(is_lowercase_hex(*value));
        EXPECT_TRUE(seen.insert(*value).second) << "repeated: " << *value;
    }
}

TEST(HashingTest, ConstantTimeEqualsComparesContentAndLength)
{
    EXPECT_TRUE(fam::constant_time_equals("token", "token"));
    EXPECT_FALSE(fam::constant_time_equals("token", "tokeN"));
    EXPECT_FALSE(fam::constant_time_equals("token", "token-longer"));
    EXPECT_FALSE(fam::constant_time_equals("", "x"));
    EXPECT_TRUE(fam::constant_time_equals("", ""));
}
