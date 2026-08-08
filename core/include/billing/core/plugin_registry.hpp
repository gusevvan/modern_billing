#pragma once

#include <string>
#include <vector>

#include "billing/billing_sdk.hpp"

namespace billing::core {

// One endpoint as seen by the core: which plugin registered it, plus the descriptor/handler the
// plugin handed over. T0: pure structural storage, no path matching or scope semantics here —
// that's Router's job (T3).
struct RegisteredEndpoint {
    std::string plugin_name;
    EndpointDescriptor descriptor;
    std::unique_ptr<EndpointHandler> handler;
};

class PluginRegistry {
public:
    void Add(const std::string& plugin_name, std::vector<EndpointRegistration> registrations);

    [[nodiscard]] const std::vector<RegisteredEndpoint>& Endpoints() const { return endpoints_; }

private:
    std::vector<RegisteredEndpoint> endpoints_;
};

} // namespace billing::core
