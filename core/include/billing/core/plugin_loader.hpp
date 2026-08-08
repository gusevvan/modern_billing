#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include "billing/core/plugin_registry.hpp"

namespace billing::core {

// Base for every error PluginLoader can raise. The whole point of the fingerprint gate
// (docs/adr/0003-plugin-abi-boundary.md) is turning an ABI mismatch into one of these instead
// of a silent memory-corruption crash on first call.
class PluginLoadError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Raised specifically when a plugin's billing_abi_fingerprint() does not match the core's own
// billing::kAbiFingerprint — i.e. it was built against a different toolchain/Boost/sanitizer
// configuration and must not be trusted with a raw C++ registration call.
class PluginAbiMismatchError : public PluginLoadError {
public:
    PluginAbiMismatchError(const std::filesystem::path& plugin_path, std::uint64_t expected,
                            std::uint64_t actual);
};

// Loads plugin .so files via dlopen, verifies their ABI fingerprint, invokes their registration
// entry point, and hands the resulting endpoints to a PluginRegistry.
//
// Loaded handles are intentionally never dlclose()'d on success: registered EndpointHandler
// objects' code lives in the mapped .so for as long as the registry holds them, and nothing in
// T0-T6 requires unloading a plugin while the process is running. Unloading is out of scope
// until a task explicitly asks for it.
class PluginLoader {
public:
    explicit PluginLoader(PluginRegistry& registry);

    void Load(const std::filesystem::path& plugin_path);

private:
    PluginRegistry& registry_;
    std::vector<void*> loaded_handles_;
};

}  // namespace billing::core
