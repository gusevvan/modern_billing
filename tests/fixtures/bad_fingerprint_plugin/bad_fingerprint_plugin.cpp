// Plugin fixture that deliberately reports a wrong ABI fingerprint, simulating a plugin built
// against a different toolchain/Boost/sanitizer configuration. Used by core_test to verify
// PluginLoader rejects it with a clear error instead of proceeding to call the (unsafe) real
// registration entry point.

#include <cstdint>
#include <cstdlib>

#include "billing/billing_sdk.hpp"

extern "C" std::uint64_t billing_abi_fingerprint() {
    return 0xdeadbeefULL;
}

extern "C" void billing_plugin_register(billing::PluginRegistrar& /*registrar*/) {
    // Must never run: PluginLoader has to reject this plugin on the fingerprint check above,
    // before ever calling into this function.
    std::abort();
}
