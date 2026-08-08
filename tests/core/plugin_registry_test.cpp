#include "billing/core/plugin_registry.hpp"

#include <memory>

#include <gtest/gtest.h>

namespace {

class NoopHandler final : public billing::EndpointHandler {
public:
    boost::asio::awaitable<billing::Response> Handle(billing::Request /*req*/) override {
        co_return billing::Response::Ok();
    }
};

std::vector<billing::EndpointRegistration> MakeRegistrations() {
    std::vector<billing::EndpointRegistration> registrations;
    registrations.push_back(billing::EndpointRegistration{
        billing::EndpointDescriptor{"/api/vps/reset", billing::HttpMethod::kPost, "vps.reset"},
        std::make_unique<NoopHandler>(),
    });
    return registrations;
}

}  // namespace

TEST(PluginRegistry, AddStoresEndpointsWithPluginName) {
    billing::core::PluginRegistry registry;

    registry.Add("vps_plugin.so", MakeRegistrations());

    ASSERT_EQ(registry.Endpoints().size(), 1U);
    const auto& endpoint = registry.Endpoints().front();
    EXPECT_EQ(endpoint.plugin_name, "vps_plugin.so");
    EXPECT_EQ(endpoint.descriptor.path, "/api/vps/reset");
    EXPECT_EQ(endpoint.descriptor.method, billing::HttpMethod::kPost);
    EXPECT_EQ(endpoint.descriptor.required_scope, "vps.reset");
    EXPECT_NE(endpoint.handler, nullptr);
}

TEST(PluginRegistry, AddAcrossMultiplePluginsAccumulates) {
    billing::core::PluginRegistry registry;

    registry.Add("plugin_a.so", MakeRegistrations());
    registry.Add("plugin_b.so", MakeRegistrations());

    ASSERT_EQ(registry.Endpoints().size(), 2U);
    EXPECT_EQ(registry.Endpoints()[0].plugin_name, "plugin_a.so");
    EXPECT_EQ(registry.Endpoints()[1].plugin_name, "plugin_b.so");
}
