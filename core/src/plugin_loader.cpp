#include "billing/core/plugin_loader.hpp"

#include <cstdint>
#include <cstring>
#include <sstream>

#include <dlfcn.h>

#include "billing/abi_fingerprint.hpp"

namespace billing::core {

namespace {

// dlsym() returns void*; converting that to a function pointer via reinterpret_cast is flagged
// by -Wpedantic (ISO C++ forbids pointer-to-function <-> pointer-to-object casts) even though
// POSIX explicitly guarantees the conversion works. memcpy-ing the bytes across is the
// POSIX-documented workaround (see the dlsym(3) man page's own example) and stays warning-free.
template <typename FunctionPointer>
FunctionPointer LoadSymbol(void* handle, const char* name,
                           const std::filesystem::path& plugin_path) {
    void* symbol = dlsym(handle, name);
    if (symbol == nullptr) {
        dlclose(handle);
        std::ostringstream message;
        message << "plugin '" << plugin_path.string() << "' is missing required symbol '" << name
                << "': " << dlerror();
        throw PluginLoadError(message.str());
    }
    static_assert(sizeof(FunctionPointer) == sizeof(symbol));
    FunctionPointer function = nullptr;
    std::memcpy(&function, &symbol, sizeof(function));
    return function;
}

} // namespace

PluginAbiMismatchError::PluginAbiMismatchError(const std::filesystem::path& plugin_path,
                                               std::uint64_t expected, std::uint64_t actual)
    : PluginLoadError([&] {
          std::ostringstream message;
          message << "plugin '" << plugin_path.string() << "' has ABI fingerprint 0x" << std::hex
                  << actual << " but core expects 0x" << expected
                  << " — built against a different toolchain/Boost/sanitizer configuration, "
                     "refusing to load";
          return message.str();
      }()) {}

PluginLoader::PluginLoader(PluginRegistry& registry) : registry_(registry) {}

void PluginLoader::Load(const std::filesystem::path& plugin_path) {
    void* handle = dlopen(plugin_path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (handle == nullptr) {
        std::ostringstream message;
        message << "failed to dlopen '" << plugin_path.string() << "': " << dlerror();
        throw PluginLoadError(message.str());
    }

    auto fingerprint_fn =
        LoadSymbol<std::uint64_t (*)()>(handle, "billing_abi_fingerprint", plugin_path);
    const std::uint64_t actual_fingerprint = fingerprint_fn();
    if (actual_fingerprint != kAbiFingerprint) {
        dlclose(handle);
        throw PluginAbiMismatchError(plugin_path, kAbiFingerprint, actual_fingerprint);
    }

    auto register_fn =
        LoadSymbol<void (*)(PluginRegistrar&)>(handle, "billing_plugin_register", plugin_path);

    PluginRegistrar registrar;
    register_fn(registrar);

    registry_.Add(plugin_path.filename().string(), registrar.ReleaseRegistrations());
    loaded_handles_.push_back(handle);
}

} // namespace billing::core
