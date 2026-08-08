#include "billing/billing_sdk.hpp"

#include <utility>

namespace billing {

void PluginRegistrar::RegisterEndpoint(EndpointDescriptor descriptor,
                                        std::unique_ptr<EndpointHandler> handler) {
    registrations_.push_back(EndpointRegistration{std::move(descriptor), std::move(handler)});
}

std::vector<EndpointRegistration> PluginRegistrar::ReleaseRegistrations() {
    return std::exchange(registrations_, {});
}

}  // namespace billing
