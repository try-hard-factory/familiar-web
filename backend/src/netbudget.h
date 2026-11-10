#pragma once

#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>

namespace fam {

// How many NEW installs one network may create in one day.
//
// The rate limiter next to this caps requests per address per minute,
// which bounds load but not inflation: a /64 hands a single machine more
// addresses than it could ever use, so per-address limits put no ceiling
// on how many distinct install ids one person can register. This does,
// per /24 or /48 (see netmask.h).
//
// It bounds two things at once. The count of unique installs stops being
// something a stranger can set to any number, and the installs table
// stops being an unbounded disk cost - every accepted new install is one
// row that lives forever.
//
// Deliberately in memory and nowhere else. A network prefix still names
// up to 256 machines, so keeping one on disk would contradict what the
// client's consent dialog says the server keeps. The cost of that choice
// is that a restart hands out fresh budgets; the per-day ceiling checked
// against the database (Db::record_launch) is what bounds the damage
// regardless, since that one survives restarts without storing anything
// about who sent what.
//
// Returning installs are never affected: an existing machine reporting
// again costs no new row and cannot inflate anything.
class NetBudget
{
public:
    // `maxNewPerDay == 0` disables the budget entirely.
    NetBudget(unsigned maxNewPerDay, std::size_t maxTrackedNetworks);

    // Whether `network` may still create a new install on `day`. Does
    // not consume anything: the caller does not yet know whether the
    // install is actually new, which only the database can say.
    //
    // would_allow() and consume() are each locked but not atomic
    // together, so two threads can both be told yes and both consume,
    // putting a network one over its budget. Left that way knowingly:
    // this is a budget measured in tens per day, and holding a lock
    // across a database transaction to make it exact would serialise
    // every request for no benefit anyone can observe.
    bool would_allow(const std::string& network, const std::string& day);

    // Called once the database has confirmed a new install was created.
    void consume(const std::string& network, const std::string& day);

    [[nodiscard]] std::size_t tracked_networks() const;

private:
    void evict_other_days(const std::string& day);

    unsigned maxNewPerDay_;
    std::size_t maxTrackedNetworks_;
    mutable std::mutex mutex_;

    struct Entry
    {
        std::string day;
        unsigned newInstalls = 0;
    };

    // Keyed by network, holding the day its counter belongs to, so a new
    // day resets the budget without a timer or a sweep.
    std::unordered_map<std::string, Entry> networks_;
};

} // namespace fam
