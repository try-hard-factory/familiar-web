#include "netbudget.h"

#include <iterator>
#include <utility>

namespace fam {

NetBudget::NetBudget(unsigned maxNewPerDay, std::size_t maxTrackedNetworks)
    : maxNewPerDay_(maxNewPerDay)
    , maxTrackedNetworks_(maxTrackedNetworks)
{}

void NetBudget::evict_other_days(const std::string& day)
{
    for (auto it = networks_.begin(); it != networks_.end();) {
        it = (it->second.day != day) ? networks_.erase(it) : std::next(it);
    }
}

bool NetBudget::would_allow(const std::string& network, const std::string& day)
{
    if (maxNewPerDay_ == 0) {
        return true;
    }

    const std::lock_guard<std::mutex> lock(mutex_);

    const auto it = networks_.find(network);
    if (it == networks_.end()) {
        return true;
    }
    // A stale counter from an earlier day is not a refusal - it is a
    // budget that has already reset. consume() overwrites it.
    if (it->second.day != day) {
        return true;
    }
    return it->second.newInstalls < maxNewPerDay_;
}

void NetBudget::consume(const std::string& network, const std::string& day)
{
    if (maxNewPerDay_ == 0) {
        return;
    }

    const std::lock_guard<std::mutex> lock(mutex_);

    const auto it = networks_.find(network);
    if (it != networks_.end()) {
        if (it->second.day != day) {
            it->second.day = day;
            it->second.newInstalls = 1;
        } else {
            // Saturates rather than wrapping: the value past the cap is
            // never read for anything but the comparison in
            // would_allow(), and an unsigned wrap would hand the network
            // a fresh budget.
            if (it->second.newInstalls < maxNewPerDay_) {
                ++it->second.newInstalls;
            }
        }
        return;
    }

    if (networks_.size() >= maxTrackedNetworks_) {
        // Table full of today's networks. Dropping other days is all
        // that can be swept; if that frees nothing, the new network is
        // simply not tracked. Not tracking means not budgeted, which is
        // the lenient direction - but the alternative is letting a flood
        // of distinct prefixes grow this map without bound, and the
        // per-day ceiling in the database still applies.
        evict_other_days(day);
        if (networks_.size() >= maxTrackedNetworks_) {
            return;
        }
    }

    networks_.emplace(network, Entry{day, 1});
}

std::size_t NetBudget::tracked_networks() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return networks_.size();
}

} // namespace fam
