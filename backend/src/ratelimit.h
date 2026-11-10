#pragma once

#include <chrono>
#include <cstddef>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

namespace fam {

// Fixed-window counter per client address.
//
// The endpoint is open, so anyone can POST any install id and inflate
// the counts. This does not prevent that - nothing short of
// authenticating clients would - it only keeps one source from doing it
// cheaply at scale, and keeps the numbers readable as a lower bound
// rather than a measurement.
//
// Addresses live in memory only, are dropped as soon as their window
// expires, and never reach the database or a log line.
class RateLimiter
{
public:
    // `perMinute == 0` disables limiting entirely.
    explicit RateLimiter(unsigned perMinute, std::size_t maxTrackedClients);

    // True when the request may proceed.
    bool allow(const std::string& clientKey);

    [[nodiscard]] std::size_t tracked_clients() const;

private:
    using Clock = std::chrono::steady_clock;

    struct Window
    {
        Clock::time_point start;
        unsigned count = 0;
    };

    void evict_expired(Clock::time_point now);

    unsigned perMinute_;
    std::size_t maxTrackedClients_;
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Window> windows_;
    Clock::time_point lastEviction_;
};

} // namespace fam
