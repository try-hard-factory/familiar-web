#include "netbudget.h"

#include <gtest/gtest.h>

#include <string>

namespace {

constexpr char kDay[] = "2026-11-08";
constexpr char kNextDay[] = "2026-11-09";

} // namespace

TEST(NetBudgetTest, ZeroDisablesTheBudget)
{
    fam::NetBudget budget(0, 8);
    for (int i = 0; i < 1000; ++i) {
        EXPECT_TRUE(budget.would_allow("203.0.113.0/24", kDay));
        budget.consume("203.0.113.0/24", kDay);
    }
    // Nothing tracked either, so a disabled budget cannot be used to
    // grow the map.
    EXPECT_EQ(budget.tracked_networks(), 0U);
}

TEST(NetBudgetTest, AllowsUpToTheCapThenRefuses)
{
    fam::NetBudget budget(3, 8);
    for (int i = 0; i < 3; ++i) {
        ASSERT_TRUE(budget.would_allow("203.0.113.0/24", kDay)) << i;
        budget.consume("203.0.113.0/24", kDay);
    }
    EXPECT_FALSE(budget.would_allow("203.0.113.0/24", kDay));
    // Still refused after further attempts - the counter saturates
    // instead of wrapping back into an allowance.
    for (int i = 0; i < 10; ++i) {
        budget.consume("203.0.113.0/24", kDay);
    }
    EXPECT_FALSE(budget.would_allow("203.0.113.0/24", kDay));
}

// would_allow() must not consume: at the point it is called the caller
// does not yet know whether the install is new, and a returning install
// has to cost nothing.
TEST(NetBudgetTest, AskingDoesNotSpendTheBudget)
{
    fam::NetBudget budget(1, 8);
    for (int i = 0; i < 20; ++i) {
        EXPECT_TRUE(budget.would_allow("203.0.113.0/24", kDay)) << i;
    }
    budget.consume("203.0.113.0/24", kDay);
    EXPECT_FALSE(budget.would_allow("203.0.113.0/24", kDay));
}

TEST(NetBudgetTest, BudgetsAreSeparatePerNetwork)
{
    fam::NetBudget budget(1, 8);
    budget.consume("203.0.113.0/24", kDay);
    EXPECT_FALSE(budget.would_allow("203.0.113.0/24", kDay));
    // One exhausted network must not lock out everyone else.
    EXPECT_TRUE(budget.would_allow("203.0.114.0/24", kDay));
    EXPECT_TRUE(budget.would_allow("2001:db8:abcd::/48", kDay));
}

// The day key is what resets the budget, with no timer and no sweep.
TEST(NetBudgetTest, ANewDayResetsTheBudget)
{
    fam::NetBudget budget(1, 8);
    budget.consume("203.0.113.0/24", kDay);
    ASSERT_FALSE(budget.would_allow("203.0.113.0/24", kDay));

    EXPECT_TRUE(budget.would_allow("203.0.113.0/24", kNextDay));
    budget.consume("203.0.113.0/24", kNextDay);
    EXPECT_FALSE(budget.would_allow("203.0.113.0/24", kNextDay));
    // One entry, not two: the stale day was overwritten rather than
    // accumulated.
    EXPECT_EQ(budget.tracked_networks(), 1U);
}

// The map must not be an attacker-controlled memory leak: a flood of
// distinct prefixes costs memory, but bounded memory.
TEST(NetBudgetTest, StopsTrackingNewNetworksAtTheCap)
{
    constexpr std::size_t kMaxTracked = 4;
    fam::NetBudget budget(10, kMaxTracked);

    for (std::size_t i = 0; i < kMaxTracked; ++i) {
        budget.consume("10.0." + std::to_string(i) + ".0/24", kDay);
    }
    EXPECT_EQ(budget.tracked_networks(), kMaxTracked);

    budget.consume("10.9.9.0/24", kDay);
    EXPECT_EQ(budget.tracked_networks(), kMaxTracked);

    // Entries left over from other days are what a full table sweeps
    // first, which frees room again.
    budget.consume("10.9.9.0/24", kNextDay);
    EXPECT_EQ(budget.tracked_networks(), 1U);
}
