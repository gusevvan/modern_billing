#include <gtest/gtest.h>

#include "billing/core/plugin_loader.hpp"

// Injected by CMake as the absolute path to the built fixture .so's — see
// target_compile_definitions(core_test ...) in tests/CMakeLists.txt.
#ifndef BILLING_TEST_VALID_PLUGIN_PATH
#error "BILLING_TEST_VALID_PLUGIN_PATH must be defined by the build system"
#endif
#ifndef BILLING_TEST_BAD_FINGERPRINT_PLUGIN_PATH
#error "BILLING_TEST_BAD_FINGERPRINT_PLUGIN_PATH must be defined by the build system"
#endif

using billing::core::PluginAbiMismatchError;
using billing::core::PluginLoader;
using billing::core::PluginLoadError;
using billing::core::PluginRegistry;

TEST(PluginLoader, LoadsCompatiblePluginAndRegistersItsEndpoints) {
    PluginRegistry registry;
    PluginLoader loader(registry);

    loader.Load(BILLING_TEST_VALID_PLUGIN_PATH);

    ASSERT_EQ(registry.Endpoints().size(), 1U);
    const auto& endpoint = registry.Endpoints().front();
    EXPECT_EQ(endpoint.descriptor.path, "/api/test/ping");
    EXPECT_EQ(endpoint.descriptor.method, billing::HttpMethod::kGet);
    EXPECT_EQ(endpoint.descriptor.required_scope, "test.ping");
    ASSERT_NE(endpoint.handler, nullptr);
}

TEST(PluginLoader, RejectsPluginWithMismatchedAbiFingerprintInsteadOfCrashing) {
    PluginRegistry registry;
    PluginLoader loader(registry);

    EXPECT_THROW(loader.Load(BILLING_TEST_BAD_FINGERPRINT_PLUGIN_PATH), PluginAbiMismatchError);
    // Rejected plugins must not leave partial registrations behind.
    EXPECT_TRUE(registry.Endpoints().empty());
}

TEST(PluginLoader, RejectsMissingPluginFileWithClearError) {
    PluginRegistry registry;
    PluginLoader loader(registry);

    EXPECT_THROW(loader.Load("/nonexistent/path/does_not_exist.so"), PluginLoadError);
}
