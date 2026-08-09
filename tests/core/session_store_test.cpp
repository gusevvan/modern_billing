#include <chrono>

#include <gtest/gtest.h>

#include "billing/core/session_store.hpp"

namespace {

using billing::core::Principal;
using billing::core::SessionStore;

// Lets tests advance "time" deterministically instead of sleeping.
class FakeClock {
public:
    SessionStore::Clock AsClock() {
        return [this] { return now_; };
    }

    void Advance(std::chrono::seconds delta) { now_ += delta; }

private:
    std::chrono::steady_clock::time_point now_ = std::chrono::steady_clock::now();
};

} // namespace

TEST(SessionStore, ResolveReturnsPrincipalForKnownSession) {
    SessionStore store;

    auto token = store.CreateSession(Principal{"user-1", {"invoice.read", "invoice.create"}});
    auto resolved = store.Resolve(token);

    ASSERT_TRUE(resolved.has_value());
    EXPECT_EQ(resolved->id, "user-1");
    EXPECT_TRUE(resolved->HasScope("invoice.read"));
    EXPECT_TRUE(resolved->HasScope("invoice.create"));
    EXPECT_FALSE(resolved->HasScope("invoice.delete"));
}

TEST(SessionStore, ResolveReturnsNulloptForUnknownToken) {
    SessionStore store;

    EXPECT_FALSE(store.Resolve("nonexistent-token").has_value());
}

TEST(SessionStore, DistinctSessionsGetDistinctTokens) {
    SessionStore store;

    auto token_a = store.CreateSession(Principal{"user-a", {}});
    auto token_b = store.CreateSession(Principal{"user-b", {}});

    EXPECT_NE(token_a, token_b);
    auto resolved_a = store.Resolve(token_a);
    ASSERT_TRUE(resolved_a.has_value());
    EXPECT_EQ(resolved_a->id, "user-a");
    auto resolved_b = store.Resolve(token_b);
    ASSERT_TRUE(resolved_b.has_value());
    EXPECT_EQ(resolved_b->id, "user-b");
}

TEST(SessionStore, ResolveReturnsNulloptOnceSessionExpires) {
    FakeClock clock;
    SessionStore store(std::chrono::seconds(30), clock.AsClock());

    auto token = store.CreateSession(Principal{"user-1", {}});
    ASSERT_TRUE(store.Resolve(token).has_value());

    clock.Advance(std::chrono::seconds(31));

    EXPECT_FALSE(store.Resolve(token).has_value());
}

TEST(SessionStore, ResolveJustBeforeExpiryStillSucceeds) {
    FakeClock clock;
    SessionStore store(std::chrono::seconds(30), clock.AsClock());

    auto token = store.CreateSession(Principal{"user-1", {}});
    clock.Advance(std::chrono::seconds(29));

    EXPECT_TRUE(store.Resolve(token).has_value());
}

TEST(SessionStore, ResolveTreatsExactTtlBoundaryAsExpired) {
    FakeClock clock;
    SessionStore store(std::chrono::seconds(30), clock.AsClock());

    auto token = store.CreateSession(Principal{"user-1", {}});
    clock.Advance(std::chrono::seconds(30));

    EXPECT_FALSE(store.Resolve(token).has_value());
}

TEST(SessionStore, PerSessionTtlOverridesDefault) {
    FakeClock clock;
    SessionStore store(std::chrono::hours(24), clock.AsClock());

    auto token = store.CreateSession(Principal{"user-1", {}}, std::chrono::seconds(5));
    clock.Advance(std::chrono::seconds(6));

    EXPECT_FALSE(store.Resolve(token).has_value());
}
