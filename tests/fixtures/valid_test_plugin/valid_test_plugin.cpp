// Minimal plugin fixture used by core_test (tests/core/plugin_loader_test.cpp) to exercise the
// real dlopen -> fingerprint-check -> registration path against an ABI-compatible .so.

#include <cstdint>
#include <memory>

#include "billing/abi_fingerprint.hpp"
#include "billing/billing_sdk.hpp"

namespace {

class PingHandler final : public billing::EndpointHandler {
public:
    boost::asio::awaitable<billing::Response> Handle(billing::Request /*req*/) override {
        co_return billing::Response::Ok();
    }
};

}  // namespace

extern "C" std::uint64_t billing_abi_fingerprint() {
    return billing::kAbiFingerprint;
}

extern "C" void billing_plugin_register(billing::PluginRegistrar& registrar) {
    registrar.RegisterEndpoint(
        billing::EndpointDescriptor{"/api/test/ping", billing::HttpMethod::kGet, "test.ping"},
        std::make_unique<PingHandler>());
}
