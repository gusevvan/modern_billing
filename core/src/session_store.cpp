#include "billing/core/session_store.hpp"

#include <algorithm>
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
    // Every 32-bit word comes straight from std::random_device (backed by getrandom()/
    // /dev/urandom on libstdc++/Linux) rather than seeding a Mersenne Twister once and drawing
    // many tokens from it: an mt19937 seeded from a single random_device word is not a CSPRNG —
    // enough observed outputs let an attacker reconstruct its internal state and predict future
    // tokens, exactly what a session token must resist. Slower per call than a seeded PRNG, but
    // token issuance is login-rate, not a hot path.
    std::random_device rd;
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (int i = 0; i < 4; ++i) {
        out << std::setw(8) << rd();
    }
    return out.str();
}

} // namespace billing::core
