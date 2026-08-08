#include "billing/core/plugin_registry.hpp"

#include <utility>

namespace billing::core {

void PluginRegistry::Add(const std::string& plugin_name,
                         std::vector<EndpointRegistration> registrations) {
    endpoints_.reserve(endpoints_.size() + registrations.size());
    for (auto& registration : registrations) {
        endpoints_.push_back(RegisteredEndpoint{
            plugin_name,
            std::move(registration.descriptor),
            std::move(registration.handler),
        });
    }
}

} // namespace billing::core
