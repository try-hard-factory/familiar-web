#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <optional>
#include <string>

namespace fam {

// One rendered response body, held for a while, with the ETag that goes
// with it.
//
// This is the piece that decides how much work a visitor costs. Without
// it, every view of the public figures is a SQLite read; with it, the
// database is read once per window no matter how many people are
// looking, and a caller who already has the body gets a 304 with no
// body at all. Behind a CDN the same value feeds Cache-Control, so most
// requests never reach this process in the first place.
class ResponseCache
{
public:
    struct Entry
    {
        std::string body;
        // Strong validator, quoted, ready to put in a header. Derived
        // from the body, so two different answers cannot share one and
        // an unchanged answer keeps it across a refresh.
        std::string etag;
    };

    explicit ResponseCache(std::chrono::seconds ttl);

    // Returns the held entry while it is younger than the TTL, and
    // otherwise calls `produce` and holds what it returns. `produce`
    // returning nullopt (a failed database read) is NOT cached and is
    // reported as nullopt - the alternative, serving the last good body
    // on, would turn an outage into numbers that are quietly stale with
    // no sign anything is wrong.
    //
    // `now` is a parameter rather than a call to the clock inside, so
    // the expiry logic is testable without sleeping.
    //
    // The lock is held across `produce`. That serialises concurrent
    // producers, which is the point: the alternative lets every thread
    // that arrives in the same millisecond do the same query.
    std::optional<Entry> fetch(
        std::chrono::steady_clock::time_point now,
        const std::function<std::optional<std::string>()>& produce);

    [[nodiscard]] std::chrono::seconds ttl() const { return ttl_; }

private:
    std::chrono::seconds ttl_;
    mutable std::mutex mutex_;
    std::optional<Entry> held_;
    std::chrono::steady_clock::time_point heldAt_{};
};

} // namespace fam
