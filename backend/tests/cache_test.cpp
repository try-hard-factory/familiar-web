#include "cache.h"

#include <gtest/gtest.h>

#include <chrono>
#include <optional>
#include <string>

// The cache decides how much work a visitor costs, so what is asserted
// here is the decision: when `produce` runs, when it does not, and that
// a failure is never held. The clock is a parameter rather than a call
// inside, so none of this waits.

TEST(ResponseCache, ProducesOncePerWindow)
{
    fam::ResponseCache cache(std::chrono::seconds(300));
    const auto start = std::chrono::steady_clock::time_point{};
    int produced = 0;
    const auto produce = [&produced]() -> std::optional<std::string> {
        ++produced;
        return "body " + std::to_string(produced);
    };

    const auto first = cache.fetch(start, produce);
    ASSERT_TRUE(first.has_value());
    EXPECT_EQ(first->body, "body 1");

    const auto second = cache.fetch(start + std::chrono::seconds(299), produce);
    ASSERT_TRUE(second.has_value());
    EXPECT_EQ(second->body, "body 1");
    EXPECT_EQ(produced, 1);

    const auto third = cache.fetch(start + std::chrono::seconds(300), produce);
    ASSERT_TRUE(third.has_value());
    EXPECT_EQ(third->body, "body 2");
    EXPECT_EQ(produced, 2);
}

TEST(ResponseCache, ZeroTtlProducesEveryTime)
{
    fam::ResponseCache cache(std::chrono::seconds(0));
    int produced = 0;
    const auto produce = [&produced]() -> std::optional<std::string> {
        ++produced;
        return "body";
    };
    const auto now = std::chrono::steady_clock::time_point{};
    cache.fetch(now, produce);
    cache.fetch(now, produce);
    EXPECT_EQ(produced, 2);
}

TEST(ResponseCache, AFailureIsNotHeld)
{
    fam::ResponseCache cache(std::chrono::seconds(300));
    const auto now = std::chrono::steady_clock::time_point{};

    EXPECT_FALSE(
        cache
            .fetch(now,
                   []() -> std::optional<std::string> { return std::nullopt; })
            .has_value());

    // A database that comes back has to be served immediately, not
    // after the window a failure would otherwise have claimed.
    const auto good = cache.fetch(now, []() -> std::optional<std::string> {
        return "body";
    });
    ASSERT_TRUE(good.has_value());
    EXPECT_EQ(good->body, "body");
}

TEST(ResponseCache, EtagFollowsTheBody)
{
    fam::ResponseCache cache(std::chrono::seconds(0));
    const auto now = std::chrono::steady_clock::time_point{};

    const auto first = cache.fetch(now, []() -> std::optional<std::string> {
        return "one";
    });
    const auto same = cache.fetch(now, []() -> std::optional<std::string> {
        return "one";
    });
    const auto other = cache.fetch(now, []() -> std::optional<std::string> {
        return "two";
    });

    ASSERT_TRUE(first && same && other);
    // Quoted, so it can go straight into a header.
    EXPECT_EQ(first->etag.front(), '"');
    EXPECT_EQ(first->etag.back(), '"');
    EXPECT_EQ(first->etag, same->etag);
    EXPECT_NE(first->etag, other->etag);
}
