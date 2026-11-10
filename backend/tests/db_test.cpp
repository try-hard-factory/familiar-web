#include "support/temp_db.h"

#include "db.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <string>

namespace {

constexpr char kIdHashA[] = "aaaa0000";
constexpr char kIdHashB[] = "bbbb1111";

// record_launch() takes a LaunchRequest so the two caps have somewhere
// to live; nearly every test here cares about neither, so they default
// to off (no per-day ceiling, network allowed) and only the cap tests
// below set them.
bool record(fam::Db& db,
            const char* idHash,
            const char* version,
            const char* day,
            fam::Db::Launch& outcome,
            std::string& error,
            bool networkAllows = true,
            std::int64_t maxNewPerDay = 0)
{
    fam::Db::LaunchRequest launch;
    launch.idHash = idHash;
    launch.version = version;
    launch.day = day;
    launch.networkMayCreateInstall = networkAllows;
    launch.maxNewInstallsPerDay = maxNewPerDay;
    return db.record_launch(launch, outcome, error);
}

} // namespace

using DbTest = TempDbTest;

TEST_F(DbTest, OpenCreatesASaltAndKeepsItAcrossReopens)
{
    const std::string salt = db_->salt();
    EXPECT_FALSE(salt.empty());

    db_.reset();
    std::string error;
    auto reopened = fam::Db::open(path_, error);
    ASSERT_NE(reopened, nullptr) << error;
    // Losing the salt would make every install look new on the next
    // start, which is why it lives in the database rather than being
    // generated per process.
    EXPECT_EQ(reopened->salt(), salt);
    db_ = std::move(reopened);
}

// This is the regression test for a bug that made every single valid
// report fail: a statement stepped to SQLITE_ROW and left open holds its
// read lock, and COMMIT then failed with "SQL statements in progress".
// It was RETURNING on the upsert at the time; the decision has since
// moved to an explicit SELECT, which is stepped to SQLITE_ROW just the
// same, so the hazard is unchanged and so is this test. Any successful
// call here would have been a 500 before the statements were scoped to
// finalize first.
TEST_F(DbTest, FirstLaunchIsNewAndTheSecondIsNot)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;

    ASSERT_TRUE(record(*db_, kIdHashA, "0.0.17", "2026-11-08", outcome, error))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::New);

    ASSERT_TRUE(record(*db_, kIdHashA, "0.0.17", "2026-11-08", outcome, error))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::Returning);

    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 1);
    EXPECT_EQ(stats->totalLaunches, 2);
}

TEST_F(DbTest, DistinctHashesCountAsDistinctInstalls)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;
    ASSERT_TRUE(record(*db_, kIdHashA, "0.0.17", "2026-11-08", outcome, error))
        << error;
    ASSERT_TRUE(record(*db_, kIdHashB, "0.0.17", "2026-11-08", outcome, error))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::New);

    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 2);
    EXPECT_EQ(stats->totalLaunches, 2);
}

TEST_F(DbTest, VersionBreakdownFollowsTheLastVersionSeen)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;
    ASSERT_TRUE(record(*db_, kIdHashA, "0.0.16", "2026-11-07", outcome, error))
        << error;
    // An upgrade: the same install reports a newer version, and must
    // move between buckets rather than appear in both.
    ASSERT_TRUE(record(*db_, kIdHashA, "0.0.17", "2026-11-08", outcome, error))
        << error;
    ASSERT_TRUE(record(*db_, kIdHashB, "0.0.16", "2026-11-08", outcome, error))
        << error;

    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 2);
    EXPECT_EQ(stats->totalLaunches, 3);
    ASSERT_EQ(stats->byVersion.size(), 2U);

    std::int64_t v16 = -1;
    std::int64_t v17 = -1;
    for (const auto& row : stats->byVersion) {
        if (row.version == "0.0.16") {
            v16 = row.installs;
        } else if (row.version == "0.0.17") {
            v17 = row.installs;
        }
    }
    EXPECT_EQ(v16, 1);
    EXPECT_EQ(v17, 1);
}

TEST_F(DbTest, DailyRowsAreKeyedByDayAndVersion)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;
    ASSERT_TRUE(record(*db_, kIdHashA, "0.0.17", "2026-11-07", outcome, error))
        << error;
    ASSERT_TRUE(record(*db_, kIdHashA, "0.0.17", "2026-11-08", outcome, error))
        << error;
    ASSERT_TRUE(record(*db_, kIdHashB, "0.0.17", "2026-11-08", outcome, error))
        << error;
    ASSERT_TRUE(record(*db_, kIdHashB, "0.0.16", "2026-11-08", outcome, error))
        << error;

    const auto stats = db_->stats(90, error);
    ASSERT_TRUE(stats.has_value()) << error;
    // (2026-11-07, 0.0.17), (2026-11-08, 0.0.17), (2026-11-08, 0.0.16).
    ASSERT_EQ(stats->recentDays.size(), 3U);

    std::int64_t launchesOn08of17 = -1;
    std::int64_t newInstallsOn08of17 = -1;
    for (const auto& row : stats->recentDays) {
        if (row.day == "2026-11-08" && row.version == "0.0.17") {
            launchesOn08of17 = row.launches;
            newInstallsOn08of17 = row.newInstalls;
        }
    }
    EXPECT_EQ(launchesOn08of17, 2);
    // Only kIdHashB was new that day on that version; kIdHashA was
    // first seen the day before.
    EXPECT_EQ(newInstallsOn08of17, 1);
}

// "Active" is last_seen within 30 days, measured by the database itself
// rather than by the client's clock - a report dated long ago must not
// count as an active install.
TEST_F(DbTest, ActiveInstallsIgnoreLongDormantOnes)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;
    ASSERT_TRUE(record(*db_, kIdHashA, "0.0.17", "2000-01-01", outcome, error))
        << error;

    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 1);
    EXPECT_EQ(stats->activeInstalls30d, 0);
}

TEST_F(DbTest, StatsOnAnEmptyDatabaseAreZeroNotAnError)
{
    std::string error;
    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 0);
    EXPECT_EQ(stats->totalLaunches, 0);
    EXPECT_EQ(stats->activeInstalls30d, 0);
    EXPECT_TRUE(stats->byVersion.empty());
    EXPECT_TRUE(stats->recentDays.empty());
}

// --db pointing into a directory that does not exist yet is an ordinary
// thing on a first run or in a fresh container. SQLITE_OPEN_CREATE
// creates the file but never the directory, and SQLite's own message for
// that case is a bare "unable to open database file" naming neither the
// path nor the cause - which is exactly how `--db /tmp/tel/t.db` with no
// /tmp/tel failed, with nothing to go on.
TEST_F(DbTest, OpenCreatesMissingParentDirectories)
{
    const std::filesystem::path nested = dir_ / "deep" / "deeper";
    ASSERT_FALSE(std::filesystem::exists(nested));

    std::string error;
    auto db = fam::Db::open((nested / "new.db").string(), error);
    ASSERT_NE(db, nullptr) << error;
    EXPECT_TRUE(std::filesystem::exists(nested / "new.db"));

    // Usable, not merely created.
    fam::Db::Launch outcome = fam::Db::Launch::Returning;
    ASSERT_TRUE(record(*db, kIdHashA, "0.0.17", "2026-11-08", outcome, error))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::New);
}

TEST_F(DbTest, OpeningAnUnwritablePathFailsWithAMessage)
{
    std::string error;
    auto db = fam::Db::open("/proc/definitely/not/writable.db", error);
    EXPECT_EQ(db, nullptr);
    ASSERT_FALSE(error.empty());
    // The path belongs in the message: a server started from a unit file
    // has no shell history to look it up in, and SQLite's own text does
    // not carry it.
    EXPECT_NE(error.find("/proc/definitely/not"), std::string::npos)
        << "message was: " << error;
}

TEST(DbUtcTodayTest, UtcTodayIsAnIsoDate)
{
    const std::string day = fam::utc_today();
    ASSERT_EQ(day.size(), 10U);
    EXPECT_EQ(day[4], '-');
    EXPECT_EQ(day[7], '-');
}

// ─── the caps ─────────────────────────────────────────────────────────

// A refused new install must cost no row: that is the whole point, since
// every accepted one is a row that lives forever and a stranger decides
// how many there are.
TEST_F(DbTest, RefusedNewInstallCreatesNoRowButStillCountsTheLaunch)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;

    ASSERT_TRUE(record(*db_,
                       kIdHashA,
                       "0.0.17",
                       "2026-11-08",
                       outcome,
                       error,
                       /*networkAllows*/ false))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::NewRefused);

    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 0);
    // Zero because totalLaunches sums the installs table, and there is
    // no row to sum. The launch is not lost, though - it lands in the
    // daily table below, which is what makes a refusal visible to the
    // operator: launches climb while new_installs stays flat. No extra
    // table and nothing stored about who was refused.
    EXPECT_EQ(stats->totalLaunches, 0);
    ASSERT_EQ(stats->recentDays.size(), 1U);
    EXPECT_EQ(stats->recentDays[0].launches, 1);
    EXPECT_EQ(stats->recentDays[0].newInstalls, 0);
}

// A machine already in the table is not inflating anything, so a
// refusing network must not break it.
TEST_F(DbTest, KnownInstallIsUnaffectedByTheNetworkBudget)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;
    ASSERT_TRUE(record(*db_, kIdHashA, "0.0.17", "2026-11-08", outcome, error))
        << error;
    ASSERT_EQ(outcome, fam::Db::Launch::New);

    ASSERT_TRUE(record(*db_,
                       kIdHashA,
                       "0.0.18",
                       "2026-11-09",
                       outcome,
                       error,
                       /*networkAllows*/ false))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::Returning);

    const auto stats = db_->stats(30, error);
    ASSERT_TRUE(stats.has_value()) << error;
    EXPECT_EQ(stats->totalInstalls, 1);
    EXPECT_EQ(stats->totalLaunches, 2);
    // The version it moved to was recorded, so a refusing network does
    // not freeze an existing install's data either.
    ASSERT_EQ(stats->byVersion.size(), 1U);
    EXPECT_EQ(stats->byVersion[0].version, "0.0.18");
}

// The per-day ceiling is the backstop that survives a restart, since the
// per-network budget is memory-only by design.
TEST_F(DbTest, PerDayCeilingStopsNewInstallsAndResetsTheNextDay)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;
    constexpr std::int64_t kCeiling = 2;

    ASSERT_TRUE(record(
        *db_, "hash1", "0.0.17", "2026-11-08", outcome, error, true, kCeiling))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::New);
    ASSERT_TRUE(record(
        *db_, "hash2", "0.0.17", "2026-11-08", outcome, error, true, kCeiling))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::New);

    ASSERT_TRUE(record(
        *db_, "hash3", "0.0.17", "2026-11-08", outcome, error, true, kCeiling))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::NewRefused);

    const auto today = db_->new_installs_on("2026-11-08", error);
    ASSERT_TRUE(today.has_value()) << error;
    EXPECT_EQ(*today, kCeiling);

    // A different day has its own allowance.
    ASSERT_TRUE(record(
        *db_, "hash3", "0.0.17", "2026-11-09", outcome, error, true, kCeiling))
        << error;
    EXPECT_EQ(outcome, fam::Db::Launch::New);
}

TEST_F(DbTest, PerDayCeilingOfZeroMeansUnlimited)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;
    for (int i = 0; i < 25; ++i) {
        const std::string hash = "hash" + std::to_string(i);
        ASSERT_TRUE(record(
            *db_, hash.c_str(), "0.0.17", "2026-11-08", outcome, error, true, 0))
            << error;
        ASSERT_EQ(outcome, fam::Db::Launch::New);
    }
    const auto today = db_->new_installs_on("2026-11-08", error);
    ASSERT_TRUE(today.has_value()) << error;
    EXPECT_EQ(*today, 25);
}

TEST_F(DbTest, NewInstallsOnReportsZeroForAnUnknownDay)
{
    std::string error;
    const auto none = db_->new_installs_on("1999-01-01", error);
    ASSERT_TRUE(none.has_value()) << error;
    EXPECT_EQ(*none, 0);
}

// recentDayCount means days, which is not what "LIMIT ?1" does on a
// table keyed by (day, version): that limits ROWS. With several live
// versions the window silently shrinks - three versions turn a
// 60-day request into 20 days - and a chart drawn from it just stops
// early, with nothing reporting an error.
TEST_F(DbTest, RecentDayCountLimitsDaysNotRows)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;

    // Three days, two versions on each: six rows, three days.
    for (const char* day : {"2026-11-07", "2026-11-08", "2026-11-09"}) {
        for (const char* version : {"0.0.16", "0.0.17"}) {
            const std::string hash = std::string(day) + version;
            ASSERT_TRUE(record(*db_, hash.c_str(), version, day, outcome, error))
                << error;
        }
    }

    const auto all = db_->stats(10, error);
    ASSERT_TRUE(all.has_value()) << error;
    EXPECT_EQ(all->recentDays.size(), 6U);

    const auto twoDays = db_->stats(2, error);
    ASSERT_TRUE(twoDays.has_value()) << error;
    // Two days, both versions on each - four rows, not two.
    ASSERT_EQ(twoDays->recentDays.size(), 4U);
    for (const auto& row : twoDays->recentDays) {
        EXPECT_NE(row.day, "2026-11-07") << "oldest day should be excluded";
    }
    EXPECT_EQ(twoDays->recentDays.front().day, "2026-11-09");
}

// Zero means the whole history, which is what the stats endpoint asks
// for - a dashboard draws every day there is. Not a detail to leave to
// SQLite's own reading of it: LIMIT 0 returns NO rows there, so the
// mapping to an unbounded query has to be explicit (see Db::stats).
TEST_F(DbTest, ZeroDayCountReturnsEveryDayOnRecord)
{
    std::string error;
    fam::Db::Launch outcome = fam::Db::Launch::Returning;

    for (const char* day :
         {"2024-01-01", "2025-06-15", "2026-11-07", "2026-11-08", "2026-11-09"}) {
        const std::string hash = std::string("h") + day;
        ASSERT_TRUE(record(*db_, hash.c_str(), "0.0.17", day, outcome, error))
            << error;
    }

    const auto all = db_->stats(0, error);
    ASSERT_TRUE(all.has_value()) << error;
    ASSERT_EQ(all->recentDays.size(), 5U);
    // Newest first, and the oldest day is present rather than cut off.
    EXPECT_EQ(all->recentDays.front().day, "2026-11-09");
    EXPECT_EQ(all->recentDays.back().day, "2024-01-01");

    // A negative count means the same thing rather than something odd.
    const auto negative = db_->stats(-3, error);
    ASSERT_TRUE(negative.has_value()) << error;
    EXPECT_EQ(negative->recentDays.size(), 5U);
}
