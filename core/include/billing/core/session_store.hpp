#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace billing::core {

// Opaque id + scope strings (architecture-proposal-v0.1 §1: "Principal — непрозрачный id + набор
// строк-скоупов (claims). Ядро сравнивает строки, не понимая их смысла."). Plugins never
// construct or inspect this beyond scope comparison — it carries no domain meaning.
struct Principal {
    std::string id;
    std::vector<std::string> scopes;

    [[nodiscard]] bool HasScope(std::string_view scope) const;
};

using SessionToken = std::string;

// Core-owned session primitive (architecture-proposal-v0.1 §1, core-implementation-plan §2):
// the auth plugin creates a session on successful login; the core resolves it into a Principal
// on every subsequent request. No other plugin ever touches a session directly.
//
// Thread-safe: Router (T3) will call Resolve() from HttpServer's worker pool.
class SessionStore {
public:
    using Clock = std::function<std::chrono::steady_clock::time_point()>;

    // clock is injectable so tests can control session expiry without sleeping; production
    // callers should leave it at the default.
    explicit SessionStore(std::chrono::seconds default_ttl = std::chrono::hours(24),
                           Clock clock = &std::chrono::steady_clock::now);

    // Generates a new opaque token for principal, valid for default_ttl, and stores the session.
    SessionToken CreateSession(Principal principal);
    SessionToken CreateSession(Principal principal, std::chrono::seconds ttl);

    // Unknown or expired token -> nullopt. Expired entries are evicted lazily on lookup.
    std::optional<Principal> Resolve(const SessionToken& token);

private:
    struct Entry {
        Principal principal;
        std::chrono::steady_clock::time_point expires_at;
    };

    SessionToken GenerateToken();

    std::chrono::seconds default_ttl_;
    Clock clock_;
    std::mutex mutex_;
    std::unordered_map<SessionToken, Entry> sessions_;
};

} // namespace billing::core
