#include "ratelimit.h"

#include <iterator>

namespace fam {

namespace {

constexpr auto kWindow = std::chrono::minutes(1);
// How often expired entries are swept. Without this the map would only
// ever grow, which is a slow memory leak an attacker controls.
constexpr auto kEvictionInterval = std::chrono::seconds(30);

} // namespace

RateLimiter::RateLimiter(unsigned perMinute, std::size_t maxTrackedClients)
    : perMinute_(perMinute)
    , maxTrackedClients_(maxTrackedClients)
    , lastEviction_(Clock::now())
{}

void RateLimiter::evict_expired(Clock::time_point now)
{
    for (auto it = windows_.begin(); it != windows_.end();) {
        it = (now - it->second.start >= kWindow) ? windows_.erase(it)
                                                 : std::next(it);
    }
    lastEviction_ = now;
}

bool RateLimiter::allow(const std::string& clientKey)
{
    if (perMinute_ == 0) {
        return true;
    }

    const auto now = Clock::now();
    const std::lock_guard<std::mutex> lock(mutex_);

    if (now - lastEviction_ >= kEvictionInterval) {
        evict_expired(now);
    }

    const auto it = windows_.find(clientKey);
    if (it != windows_.end()) {
        if (now - it->second.start >= kWindow) {
            it->second.start = now;
            it->second.count = 1;
            return true;
        }
        if (it->second.count >= perMinute_) {
            return false;
        }
        ++it->second.count;
        return true;
    }

    if (windows_.size() >= maxTrackedClients_) {
        // The table is full of live windows. Sweeping again will not
        // help (eviction just ran, or every entry is still inside its
        // window), so the choice is between unbounded memory and
        // rejecting new addresses. Rejecting is the safe direction: a
        // flood from many addresses is exactly when the cap is reached,
        // and a genuine client retries tomorrow.
        evict_expired(now);
        if (windows_.size() >= maxTrackedClients_) {
            return false;
        }
    }

    windows_.emplace(clientKey, Window{now, 1});
    return true;
}

std::size_t RateLimiter::tracked_clients() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return windows_.size();
}

} // namespace fam
