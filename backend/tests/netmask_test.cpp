#include "netmask.h"

#include <gtest/gtest.h>

#include <string>

// The prefix is what the per-network budget is keyed by, so getting it
// wrong is either a budget that separates nobody (everything in one
// bucket) or one that bounds nothing (every request its own bucket).

TEST(NetworkPrefixTest, Ipv4CollapsesToSlash24)
{
    EXPECT_EQ(fam::network_prefix("203.0.113.9"), "203.0.113.0/24");
    EXPECT_EQ(fam::network_prefix("203.0.113.254"), "203.0.113.0/24");
    EXPECT_EQ(fam::network_prefix("10.0.0.1"), "10.0.0.0/24");
    EXPECT_EQ(fam::network_prefix("127.0.0.1"), "127.0.0.0/24");

    // Same /24 -> same bucket; neighbouring /24 -> a different one.
    EXPECT_EQ(fam::network_prefix("203.0.113.1"),
              fam::network_prefix("203.0.113.200"));
    EXPECT_NE(fam::network_prefix("203.0.113.1"),
              fam::network_prefix("203.0.114.1"));
}

TEST(NetworkPrefixTest, Ipv6CollapsesToSlash48)
{
    EXPECT_EQ(fam::network_prefix("2001:db8:abcd:1234::1"),
              "2001:db8:abcd::/48");
    // Everything inside one /48 shares a bucket - which is the point: a
    // single machine can hold an entire /64, so a per-address budget
    // would be no budget at all.
    EXPECT_EQ(fam::network_prefix("2001:db8:abcd:1234::1"),
              fam::network_prefix("2001:db8:abcd:ffff:ffff:ffff:ffff:ffff"));
    EXPECT_NE(fam::network_prefix("2001:db8:abcd::1"),
              fam::network_prefix("2001:db8:abce::1"));
}

// The compressed form is why this uses inet_pton instead of splitting on
// ':' - "the first three groups" is not a textual operation. These two
// spellings denote the same address and must land in the same bucket.
TEST(NetworkPrefixTest, CompressedAndExpandedFormsAgree)
{
    EXPECT_EQ(fam::network_prefix("2001:db8::1"),
              fam::network_prefix("2001:0db8:0000:0000:0000:0000:0000:0001"));
    EXPECT_EQ(fam::network_prefix("2001:db8::1"), "2001:db8:0::/48");
    EXPECT_EQ(fam::network_prefix("::1"), "0:0:0::/48");
}

// A dual-stack listener reports IPv4 clients as ::ffff:a.b.c.d. Treating
// those as IPv6 would give every IPv4 client its own /48 and defeat the
// budget entirely.
TEST(NetworkPrefixTest, Ipv4MappedAddressesAreTreatedAsIpv4)
{
    EXPECT_EQ(fam::network_prefix("::ffff:203.0.113.9"), "203.0.113.0/24");
    EXPECT_EQ(fam::network_prefix("::ffff:203.0.113.9"),
              fam::network_prefix("203.0.113.9"));
}

// Unparseable input buckets per-client rather than collapsing every
// caller into one shared bucket, which would let one address exhaust
// everybody's budget.
TEST(NetworkPrefixTest, UnparseableInputIsReturnedUnchanged)
{
    EXPECT_EQ(fam::network_prefix(""), "");
    EXPECT_EQ(fam::network_prefix("not-an-address"), "not-an-address");
    EXPECT_EQ(fam::network_prefix("203.0.113.9:443"), "203.0.113.9:443");
    EXPECT_EQ(fam::network_prefix("999.999.999.999"), "999.999.999.999");
    EXPECT_NE(fam::network_prefix("junk-a"), fam::network_prefix("junk-b"));
}
