#include "db.h"

#include "hashing.h"

#include <array>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <system_error>
#include <utility>

#include <sqlite3.h>

namespace fam {

namespace {

constexpr int kSaltBytes = 32;
constexpr char kSaltKey[] = "install_id_salt";
constexpr char kSchemaVersionKey[] = "schema_version";
constexpr int kSchemaVersion = 1;

// RAII for a prepared statement. Every early return in this file would
// otherwise have to remember sqlite3_finalize().
class Stmt
{
public:
    Stmt() = default;

    ~Stmt() { sqlite3_finalize(stmt_); }

    Stmt(const Stmt&) = delete;
    Stmt& operator=(const Stmt&) = delete;
    Stmt(Stmt&& other) noexcept
        : stmt_(std::exchange(other.stmt_, nullptr))
    {}
    Stmt& operator=(Stmt&& other) noexcept
    {
        if (this != &other) {
            sqlite3_finalize(stmt_);
            stmt_ = std::exchange(other.stmt_, nullptr);
        }
        return *this;
    }

    bool prepare(sqlite3* db, const char* sql, std::string& error)
    {
        sqlite3_finalize(stmt_);
        stmt_ = nullptr;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK) {
            error = sqlite3_errmsg(db);
            return false;
        }
        return true;
    }

    [[nodiscard]] sqlite3_stmt* get() const { return stmt_; }

    bool bind_text(int index, const std::string& value)
    {
        return sqlite3_bind_text(stmt_,
                                 index,
                                 value.c_str(),
                                 static_cast<int>(value.size()),
                                 SQLITE_TRANSIENT)
               == SQLITE_OK;
    }

    bool bind_int(int index, int value)
    {
        return sqlite3_bind_int(stmt_, index, value) == SQLITE_OK;
    }

    [[nodiscard]] std::string column_text(int index) const
    {
        const auto* text = sqlite3_column_text(stmt_, index);
        if (text == nullptr) {
            return {};
        }
        return std::string(reinterpret_cast<const char*>(text),
                           static_cast<std::size_t>(
                               sqlite3_column_bytes(stmt_, index)));
    }

    [[nodiscard]] std::int64_t column_int64(int index) const
    {
        return sqlite3_column_int64(stmt_, index);
    }

private:
    sqlite3_stmt* stmt_ = nullptr;
};

} // namespace

std::string utc_today()
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &seconds);
#else
    gmtime_r(&seconds, &tm);
#endif
    std::array<char, 16> buffer{};
    const std::size_t written
        = std::strftime(buffer.data(), buffer.size(), "%Y-%m-%d", &tm);
    return std::string(buffer.data(), written);
}

Db::~Db()
{
    sqlite3_close(handle_);
}

bool Db::exec(const char* sql, std::string& error)
{
    char* message = nullptr;
    if (sqlite3_exec(handle_, sql, nullptr, nullptr, &message) != SQLITE_OK) {
        error = message != nullptr ? message : "sqlite3_exec failed";
        sqlite3_free(message);
        return false;
    }
    return true;
}

std::unique_ptr<Db> Db::open(const std::string& path, std::string& error)
{
    // Can't use make_unique: the constructor is private so nothing
    // outside can produce a half-initialised Db.
    std::unique_ptr<Db> db(new Db());

    // SQLITE_OPEN_CREATE creates the FILE, never the directory above
    // it, and SQLite's own message for a missing directory is the
    // unhelpful "unable to open database file" - it names neither the
    // path nor the actual cause. Measured: `--db /tmp/tel/t.db` with no
    // /tmp/tel exits with exactly that and nothing else to go on.
    //
    // --db pointing somewhere that does not exist yet is an ordinary
    // thing to do on a first run or in a fresh container, so the
    // directory is created here rather than demanded of the operator.
    const std::filesystem::path parent
        = std::filesystem::path(path).parent_path();
    if (!parent.empty() && !std::filesystem::exists(parent)) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            error = "could not create the directory for the database ("
                    + parent.string() + "): " + ec.message();
            return nullptr;
        }
    }

    // NOMUTEX would be wrong here even with our own mutex_, because
    // stats() and record_launch() can run concurrently on Crow's thread
    // pool and only the latter takes the lock for a whole transaction.
    const int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE;
    if (sqlite3_open_v2(path.c_str(), &db->handle_, flags, nullptr)
        != SQLITE_OK) {
        // The path is part of the message on purpose: SQLite's own text
        // does not carry it, and a server started from a unit file has
        // no shell history to look it up in.
        const std::string reason = db->handle_ != nullptr
                                       ? sqlite3_errmsg(db->handle_)
                                       : "unknown error";
        error = "could not open the database file " + path + ": " + reason;
        return nullptr;
    }

    // Waits instead of returning SQLITE_BUSY immediately. Two threads
    // hitting the same write transaction is normal here, not an error.
    sqlite3_busy_timeout(db->handle_, 5000);

    if (!db->apply_schema(error)) {
        return nullptr;
    }
    if (!db->ensure_salt(error)) {
        return nullptr;
    }
    return db;
}

bool Db::apply_schema(std::string& error)
{
    // WAL so a long stats() read does not block launch writes.
    if (!exec("PRAGMA journal_mode=WAL;", error)) {
        return false;
    }
    if (!exec("PRAGMA synchronous=NORMAL;", error)) {
        return false;
    }
    if (!exec("PRAGMA foreign_keys=ON;", error)) {
        return false;
    }

    static constexpr char kSchema[] = R"(
CREATE TABLE IF NOT EXISTS meta (
    key   TEXT PRIMARY KEY NOT NULL,
    value TEXT NOT NULL
) STRICT;

CREATE TABLE IF NOT EXISTS installs (
    id_hash      TEXT PRIMARY KEY NOT NULL,
    first_seen   TEXT NOT NULL,
    last_seen    TEXT NOT NULL,
    last_version TEXT NOT NULL,
    launches     INTEGER NOT NULL DEFAULT 0
) STRICT;

CREATE INDEX IF NOT EXISTS installs_last_seen ON installs(last_seen);

CREATE TABLE IF NOT EXISTS daily (
    day          TEXT NOT NULL,
    version      TEXT NOT NULL,
    launches     INTEGER NOT NULL DEFAULT 0,
    new_installs INTEGER NOT NULL DEFAULT 0,
    PRIMARY KEY (day, version)
) STRICT;
)";

    if (!exec(kSchema, error)) {
        return false;
    }

    // Recorded so a future change has something to migrate from; nothing
    // reads it yet beyond refusing a database from a newer build.
    Stmt select;
    if (!select.prepare(handle_,
                        "SELECT value FROM meta WHERE key = ?1;",
                        error)) {
        return false;
    }
    if (!select.bind_text(1, kSchemaVersionKey)) {
        error = "could not bind schema version key";
        return false;
    }

    const int step = sqlite3_step(select.get());
    if (step == SQLITE_ROW) {
        const std::string stored = select.column_text(0);
        if (stored != std::to_string(kSchemaVersion)) {
            error = "database schema_version is " + stored
                    + ", this build "
                      "understands "
                    + std::to_string(kSchemaVersion);
            return false;
        }
        return true;
    }
    if (step != SQLITE_DONE) {
        error = sqlite3_errmsg(handle_);
        return false;
    }

    Stmt insert;
    if (!insert.prepare(handle_,
                        "INSERT INTO meta(key, value) VALUES(?1, ?2);",
                        error)) {
        return false;
    }
    if (!insert.bind_text(1, kSchemaVersionKey)
        || !insert.bind_text(2, std::to_string(kSchemaVersion))) {
        error = "could not bind schema version";
        return false;
    }
    if (sqlite3_step(insert.get()) != SQLITE_DONE) {
        error = sqlite3_errmsg(handle_);
        return false;
    }
    return true;
}

bool Db::ensure_salt(std::string& error)
{
    Stmt select;
    if (!select.prepare(handle_,
                        "SELECT value FROM meta WHERE key = ?1;",
                        error)) {
        return false;
    }
    if (!select.bind_text(1, kSaltKey)) {
        error = "could not bind salt key";
        return false;
    }

    const int step = sqlite3_step(select.get());
    if (step == SQLITE_ROW) {
        salt_ = select.column_text(0);
        if (salt_.empty()) {
            error = "stored salt is empty";
            return false;
        }
        return true;
    }
    if (step != SQLITE_DONE) {
        error = sqlite3_errmsg(handle_);
        return false;
    }

    const auto generated = random_hex(kSaltBytes);
    if (!generated) {
        // Deliberately fatal. A weaker fallback would silently make
        // every stored hash guessable from a known install id.
        error = "system RNG failed, refusing to start without a real salt";
        return false;
    }

    Stmt insert;
    if (!insert.prepare(handle_,
                        "INSERT INTO meta(key, value) VALUES(?1, ?2);",
                        error)) {
        return false;
    }
    if (!insert.bind_text(1, kSaltKey) || !insert.bind_text(2, *generated)) {
        error = "could not bind generated salt";
        return false;
    }
    if (sqlite3_step(insert.get()) != SQLITE_DONE) {
        error = sqlite3_errmsg(handle_);
        return false;
    }

    salt_ = *generated;
    return true;
}

bool Db::record_launch(const LaunchRequest& launch,
                       Launch& outcome,
                       std::string& error)
{
    const std::lock_guard<std::mutex> lock(mutex_);

    // IMMEDIATE rather than DEFERRED: this transaction always writes, so
    // taking the write lock up front turns a mid-transaction SQLITE_BUSY
    // (which would need the whole thing retried) into a wait at the
    // start, handled by the busy timeout set in open().
    if (!exec("BEGIN IMMEDIATE;", error)) {
        return false;
    }

    bool committed = false;
    // Any failure below must not leave the connection inside a
    // transaction, or every later request on this connection fails too.
    struct Rollback
    {
        Db* db;
        const bool* committed;
        ~Rollback()
        {
            if (!*committed) {
                std::string ignored;
                db->exec("ROLLBACK;", ignored);
            }
        }
    } rollback{this, &committed};

    // Each statement lives in its own scope so that it is finalized
    // before COMMIT runs. Not cosmetic: a statement stepped to
    // SQLITE_ROW and left open still holds its read lock, and COMMIT
    // then fails with "cannot commit transaction - SQL statements in
    // progress". Both SELECTs below are stepped to SQLITE_ROW, so that
    // is the normal path here - without the scopes every single launch
    // would 500, which is exactly what happened once already.
    bool known = false;
    {
        Stmt select;
        if (!select.prepare(handle_,
                            "SELECT 1 FROM installs WHERE id_hash = ?1;",
                            error)) {
            return false;
        }
        if (!select.bind_text(1, launch.idHash)) {
            error = "could not bind install lookup";
            return false;
        }
        const int step = sqlite3_step(select.get());
        if (step != SQLITE_ROW && step != SQLITE_DONE) {
            error = sqlite3_errmsg(handle_);
            return false;
        }
        known = step == SQLITE_ROW;
    }

    // The decision is made BEFORE the write, which is the whole reason
    // this is a SELECT and not the RETURNING clause it used to be:
    // RETURNING reports what a row became, and by then the row exists.
    outcome = known ? Launch::Returning : Launch::New;

    if (!known) {
        if (!launch.networkMayCreateInstall) {
            outcome = Launch::NewRefused;
        } else if (launch.maxNewInstallsPerDay > 0) {
            Stmt today;
            if (!today.prepare(handle_,
                               "SELECT COALESCE(SUM(new_installs), 0) FROM "
                               "daily WHERE day = ?1;",
                               error)) {
                return false;
            }
            if (!today.bind_text(1, launch.day)) {
                error = "could not bind day for the new-install ceiling";
                return false;
            }
            if (sqlite3_step(today.get()) != SQLITE_ROW) {
                error = sqlite3_errmsg(handle_);
                return false;
            }
            if (today.column_int64(0) >= launch.maxNewInstallsPerDay) {
                outcome = Launch::NewRefused;
            }
        }
    }

    // Skipped entirely for a refused new install: there is no row to
    // update, and creating one is precisely what the cap exists to
    // prevent. The launch is still counted in daily below, so the
    // refusal is visible as launches climbing while new_installs does
    // not - no extra table and nothing stored about who was refused.
    if (outcome != Launch::NewRefused) {
        Stmt upsert;
        static constexpr char kUpsert[] = R"(
INSERT INTO installs(id_hash, first_seen, last_seen, last_version, launches)
VALUES (?1, ?2, ?2, ?3, 1)
ON CONFLICT(id_hash) DO UPDATE SET
    last_seen    = ?2,
    last_version = ?3,
    launches     = launches + 1;
)";
        if (!upsert.prepare(handle_, kUpsert, error)) {
            return false;
        }
        if (!upsert.bind_text(1, launch.idHash)
            || !upsert.bind_text(2, launch.day)
            || !upsert.bind_text(3, launch.version)) {
            error = "could not bind launch row";
            return false;
        }
        if (sqlite3_step(upsert.get()) != SQLITE_DONE) {
            error = sqlite3_errmsg(handle_);
            return false;
        }
    }

    {
        Stmt daily;
        static constexpr char kDaily[] = R"(
INSERT INTO daily(day, version, launches, new_installs)
VALUES (?1, ?2, 1, ?3)
ON CONFLICT(day, version) DO UPDATE SET
    launches     = launches + 1,
    new_installs = new_installs + ?3;
)";
        if (!daily.prepare(handle_, kDaily, error)) {
            return false;
        }
        if (!daily.bind_text(1, launch.day)
            || !daily.bind_text(2, launch.version)
            || !daily.bind_int(3, outcome == Launch::New ? 1 : 0)) {
            error = "could not bind daily row";
            return false;
        }
        if (sqlite3_step(daily.get()) != SQLITE_DONE) {
            error = sqlite3_errmsg(handle_);
            return false;
        }
    }

    if (!exec("COMMIT;", error)) {
        return false;
    }
    committed = true;
    return true;
}

std::optional<std::int64_t> Db::new_installs_on(const std::string& day,
                                                std::string& error)
{
    const std::lock_guard<std::mutex> lock(mutex_);

    Stmt today;
    if (!today.prepare(handle_,
                       "SELECT COALESCE(SUM(new_installs), 0) FROM daily "
                       "WHERE day = ?1;",
                       error)) {
        return std::nullopt;
    }
    if (!today.bind_text(1, day)) {
        error = "could not bind day";
        return std::nullopt;
    }
    if (sqlite3_step(today.get()) != SQLITE_ROW) {
        error = sqlite3_errmsg(handle_);
        return std::nullopt;
    }
    return today.column_int64(0);
}

std::optional<Db::Stats> Db::stats(int recentDayCount, std::string& error)
{
    Stats stats;

    {
        Stmt totals;
        if (!totals.prepare(handle_,
                            "SELECT COUNT(*), COALESCE(SUM(launches), 0) "
                            "FROM installs;",
                            error)) {
            return std::nullopt;
        }
        if (sqlite3_step(totals.get()) != SQLITE_ROW) {
            error = sqlite3_errmsg(handle_);
            return std::nullopt;
        }
        stats.totalInstalls = totals.column_int64(0);
        stats.totalLaunches = totals.column_int64(1);
    }

    {
        Stmt active;
        if (!active.prepare(handle_,
                            "SELECT COUNT(*) FROM installs WHERE last_seen >= "
                            "date('now', '-30 days');",
                            error)) {
            return std::nullopt;
        }
        if (sqlite3_step(active.get()) != SQLITE_ROW) {
            error = sqlite3_errmsg(handle_);
            return std::nullopt;
        }
        stats.activeInstalls30d = active.column_int64(0);
    }

    {
        Stmt byVersion;
        if (!byVersion.prepare(handle_,
                               "SELECT last_version, COUNT(*) FROM installs "
                               "GROUP BY last_version ORDER BY COUNT(*) DESC;",
                               error)) {
            return std::nullopt;
        }
        while (sqlite3_step(byVersion.get()) == SQLITE_ROW) {
            stats.byVersion.push_back(VersionRow{byVersion.column_text(0),
                                                 byVersion.column_int64(1)});
        }
    }

    {
        Stmt recent;
        // LIMIT on the DISTINCT days, not on the rows. The table's key
        // is (day, version), so a bare "LIMIT ?1" returns ?1 ROWS -
        // which with three live versions is twenty days, not sixty, and
        // a chart built from it simply stops early with no error
        // anywhere. The parameter was always named recentDayCount; it
        // was the query that did not keep that promise.
        //
        // Newest days that HAVE data, rather than a date('now', '-N
        // days') window: the result is then independent of the clock,
        // which also keeps tests that use fixed dates from expiring
        // once those dates fall out of the window.
        if (!recent.prepare(handle_,
                            "SELECT day, version, launches, new_installs "
                            "FROM daily WHERE day IN ("
                            "SELECT DISTINCT day FROM daily "
                            "ORDER BY day DESC LIMIT ?1) "
                            "ORDER BY day DESC, version ASC;",
                            error)) {
            return std::nullopt;
        }
        // SQLite treats a NEGATIVE limit as no limit at all, while
        // LIMIT 0 returns zero rows - so "all of it" has to be mapped to
        // -1 here, not passed through. Measured, not assumed: LIMIT -1
        // and LIMIT -5 both returned every row, LIMIT 0 returned none.
        const int limit = recentDayCount > 0 ? recentDayCount : -1;
        if (!recent.bind_int(1, limit)) {
            error = "could not bind day count";
            return std::nullopt;
        }
        while (sqlite3_step(recent.get()) == SQLITE_ROW) {
            stats.recentDays.push_back(DailyRow{recent.column_text(0),
                                                recent.column_text(1),
                                                recent.column_int64(2),
                                                recent.column_int64(3)});
        }
    }

    return stats;
}

} // namespace fam
