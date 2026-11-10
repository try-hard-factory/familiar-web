#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

struct sqlite3;

namespace fam {

// What the database deliberately does NOT hold:
//  - no IP addresses, in any table or log line - not even hashed. The
//    per-network budget that bounds how many installs one sender may
//    create keeps its keys in memory only, and a network prefix still
//    names up to 256 machines, which is why it stays off disk
//    (see netbudget.h);
//  - no raw install ids, only salted SHA-256 (see install_id_hash);
//  - no timestamp finer than a calendar day.
//
// That is the whole reason the schema looks this coarse. It answers
// "how many installs, how many launches, which versions" and cannot
// answer "when was this person using it", which is not a limitation to
// be fixed later.
class Db
{
public:
    struct DailyRow
    {
        std::string day;
        std::string version;
        std::int64_t launches = 0;
        std::int64_t newInstalls = 0;
    };

    struct VersionRow
    {
        std::string version;
        std::int64_t installs = 0;
    };

    struct Stats
    {
        std::int64_t totalInstalls = 0;
        std::int64_t totalLaunches = 0;
        // Installs whose last_seen is within the last 30 days.
        std::int64_t activeInstalls30d = 0;
        std::vector<VersionRow> byVersion;
        std::vector<DailyRow> recentDays;
    };

    // Opens (creating if needed), applies the schema, and makes sure a
    // salt exists. Returns nullptr and fills `error` on failure.
    static std::unique_ptr<Db> open(const std::string& path, std::string& error);

    ~Db();

    Db(const Db&) = delete;
    Db& operator=(const Db&) = delete;
    Db(Db&&) = delete;
    Db& operator=(Db&&) = delete;

    // The per-deployment salt from the meta table, generated on first
    // open. Never logged, never served.
    [[nodiscard]] const std::string& salt() const { return salt_; }

    // What one report did to the stored counts.
    enum class Launch : std::uint8_t {
        // A hash already in the table reported again.
        Returning,
        // A hash never seen before; a row was created for it.
        New,
        // A hash never seen before, but a cap was reached, so NO row
        // was created. The launch is still counted. See
        // LaunchRequest's fields for which cap, and NetBudget for why
        // refusing beats letting the table grow on a stranger's word.
        NewRefused
    };

    struct LaunchRequest
    {
        std::string idHash;
        std::string version;
        // The server's own UTC date. The client never gets to say when
        // something happened.
        std::string day;

        // False when the reporting network has already created its
        // quota of new installs today (NetBudget). A returning install
        // is unaffected either way.
        bool networkMayCreateInstall = true;

        // Ceiling on new installs across all networks for one day;
        // 0 disables it. Checked inside the transaction against the
        // daily table, so it survives a restart - unlike the
        // per-network budget, which is memory-only by design.
        std::int64_t maxNewInstallsPerDay = 0;
    };

    // One install upsert plus one daily counter bump, in a single
    // transaction. Counting unique installs this way needs no per-launch
    // timestamps at all.
    bool record_launch(const LaunchRequest& launch,
                       Launch& outcome,
                       std::string& error);

    // New installs recorded across every version on `day`. Exposed for
    // the operator and for tests; record_launch() runs its own copy of
    // this query inside the transaction, where it is race-free.
    std::optional<std::int64_t> new_installs_on(const std::string& day,
                                                std::string& error);

    // `recentDayCount` is a number of DAYS, each of which may carry one
    // row per version in use that day. Zero or less means every day on
    // record: the daily table holds one row per (day, version), so the
    // whole history is on the order of a thousand rows a year - small
    // enough to serve in full, unlike anything keyed per launch.
    std::optional<Stats> stats(int recentDayCount, std::string& error);

private:
    Db() = default;

    bool apply_schema(std::string& error);
    bool ensure_salt(std::string& error);
    bool exec(const char* sql, std::string& error);

    sqlite3* handle_ = nullptr;
    std::string salt_;
    // sqlite3 is compiled serialized, but a transaction is several
    // statements that must not interleave with another thread's - Crow
    // serves on a thread pool, so the transaction itself needs the lock.
    std::mutex mutex_;
};

// "YYYY-MM-DD" for the current UTC day.
std::string utc_today();

} // namespace fam
