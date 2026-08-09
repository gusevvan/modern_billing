#include "billing/core/session_store.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>
#include <utility>

namespace billing::core {

bool Principal::HasScope(std::string_view scope) const {
    return std::find(scopes.begin(), scopes.end(), scope) != scopes.end();
}

SessionStore::SessionStore(std::chrono::seconds default_ttl, Clock clock)
    : default_ttl_(default_ttl), clock_(std::move(clock)) {}

SessionToken SessionStore::CreateSession(Principal principal) {
    return CreateSession(std::move(principal), default_ttl_);
}

SessionToken SessionStore::CreateSession(Principal principal, std::chrono::seconds ttl) {
    auto token = GenerateToken();
    std::lock_guard lock(mutex_);
    sessions_.insert_or_assign(token, Entry{std::move(principal), clock_() + ttl});
    return token;
}

std::optional<Principal> SessionStore::Resolve(const SessionToken& token) {
    std::lock_guard lock(mutex_);
    auto it = sessions_.find(token);
    if (it == sessions_.end()) {
        return std::nullopt;
    }
    if (clock_() >= it->second.expires_at) {
        sessions_.erase(it);
        return std::nullopt;
    }
    return it->second.principal;
}

SessionToken SessionStore::GenerateToken() {
    // Not derived from any predictable state (session id, timestamp, counter) — 128 bits from a
    // CSPRNG-backed random_device, hex-encoded. Good enough for an unguessable bearer token;
    // revisit only if profiling shows random_device is a bottleneck (it isn't for login-rate
    // token issuance).
    static thread_local std::mt19937_64 engine{std::random_device{}()};
    std::uniform_int_distribution<std::uint64_t> dist;
    std::array<std::uint64_t, 2> words{dist(engine), dist(engine)};

    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (auto word : words) {
        out << std::setw(16) << word;
    }
    return out.str();
}

} // namespace billing::core
