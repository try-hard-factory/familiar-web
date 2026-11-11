#include "cache.h"

#include "hashing.h"

#include <utility>

namespace fam {

namespace {

// Sixteen hex characters of the body's SHA-256. The full digest would
// also work; this is short enough to read in a log line and still far
// past any chance of two answers from this server colliding.
std::string etag_for(const std::string& body)
{
    return "\"" + sha256_hex(body).substr(0, 16) + "\"";
}

} // namespace

ResponseCache::ResponseCache(std::chrono::seconds ttl)
    : ttl_(ttl)
{}

std::optional<ResponseCache::Entry> ResponseCache::fetch(
    std::chrono::steady_clock::time_point now,
    const std::function<std::optional<std::string>()>& produce)
{
    const std::lock_guard<std::mutex> guard(mutex_);
    if (held_ && now - heldAt_ < ttl_) {
        return held_;
    }

    std::optional<std::string> body = produce();
    if (!body) {
        return std::nullopt;
    }

    Entry entry;
    entry.etag = etag_for(*body);
    entry.body = std::move(*body);
    held_ = std::move(entry);
    heldAt_ = now;
    return held_;
}

} // namespace fam
