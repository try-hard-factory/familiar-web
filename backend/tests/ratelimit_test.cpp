#include "ratelimit.h"

#include <gtest/gtest.h>

#include <string>

// Nothing here waits for a window to expire: a fixed-window counter
// measured against the real clock would mean a test that sleeps a
// minute. What is asserted is the behaviour inside one window, which is
// where the decisions actually are.

TEST(RateLimiterTest, ZeroPerMinuteDisablesLimiting)
{
    fam::RateLimiter limiter(0, 4);
    for (int i = 0; i < 1000; ++i) {
        EXPECT_TRUE(limiter.allow("10.0.0.1"));
    }
    // Nothing is tracked either, so a disabled limiter cannot be used to
    // grow the table.
    EXPECT_EQ(limiter.tracked_clients(), 0U);
}

TEST(RateLimiterTest, AllowsUpToTheCapThenRefuses)
{
    fam::RateLimiter limiter(3, 16);
    EXPECT_TRUE(limiter.allow("10.0.0.1"));
    EXPECT_TRUE(limiter.allow("10.0.0.1"));
    EXPECT_TRUE(limiter.allow("10.0.0.1"));
    EXPECT_FALSE(limiter.allow("10.0.0.1"));
    EXPECT_FALSE(limiter.allow("10.0.0.1"));
}

TEST(RateLimiterTest, CountsPerClientNotGlobally)
{
    fam::RateLimiter limiter(1, 16);
    EXPECT_TRUE(limiter.allow("10.0.0.1"));
    EXPECT_FALSE(limiter.allow("10.0.0.1"));
    // One noisy address must not lock everyone else out.
    EXPECT_TRUE(limiter.allow("10.0.0.2"));
    EXPECT_EQ(limiter.tracked_clients(), 2U);
}

// The cap is what stops the table being an attacker-controlled memory
// leak: once it is full of live windows, new addresses are refused
// rather than admitted.
TEST(RateLimiterTest, StopsTrackingNewClientsAtTheCap)
{
    constexpr std::size_t kMaxTracked = 4;
    fam::RateLimiter limiter(10, kMaxTracked);

    for (std::size_t i = 0; i < kMaxTracked; ++i) {
        EXPECT_TRUE(limiter.allow("10.0.0." + std::to_string(i)));
    }
    EXPECT_EQ(limiter.tracked_clients(), kMaxTracked);

    EXPECT_FALSE(limiter.allow("10.0.1.1"));
    EXPECT_EQ(limiter.tracked_clients(), kMaxTracked);

    // Addresses already in the table keep working - the cap refuses new
    // entries, it does not start refusing everybody.
    EXPECT_TRUE(limiter.allow("10.0.0.0"));
}
