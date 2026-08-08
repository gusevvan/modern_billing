# Shared plugin SDK: compiled from the same source into both the core and every plugin, under
# the same toolchain (docs/adr/0003-plugin-abi-boundary.md). Not a prebuilt vendor binary.

configure_file(
    include/billing/abi_fingerprint.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated_include/billing/abi_fingerprint.hpp
    @ONLY
)

add_library(billing_sdk STATIC src/plugin_registrar.cpp)

target_include_directories(billing_sdk PUBLIC
    include
    ${CMAKE_CURRENT_BINARY_DIR}/generated_include
)

target_link_libraries(billing_sdk PUBLIC project_options boost::boost)
