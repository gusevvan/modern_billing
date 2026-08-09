find_package(GTest REQUIRED)

add_executable(smoke_test smoke_test.cpp)
target_link_libraries(smoke_test PRIVATE project_options GTest::gtest GTest::gtest_main)

# --- T0: plugin SDK registration + core-side reception ---

# Fixture plugins, built as real .so's and dlopen()'d by core_test — not linked into it.
add_library(valid_test_plugin MODULE fixtures/valid_test_plugin/valid_test_plugin.cpp)
target_link_libraries(valid_test_plugin PRIVATE billing_sdk)

add_library(bad_fingerprint_plugin MODULE fixtures/bad_fingerprint_plugin/bad_fingerprint_plugin.cpp)
target_link_libraries(bad_fingerprint_plugin PRIVATE billing_sdk)

add_executable(core_test
    core/plugin_registry_test.cpp
    core/plugin_loader_test.cpp
    core/http_server_test.cpp
    core/session_store_test.cpp
)
target_link_libraries(core_test PRIVATE billing_core project_options GTest::gtest GTest::gtest_main)
target_compile_definitions(core_test PRIVATE
    BILLING_TEST_VALID_PLUGIN_PATH="$<TARGET_FILE:valid_test_plugin>"
    BILLING_TEST_BAD_FINGERPRINT_PLUGIN_PATH="$<TARGET_FILE:bad_fingerprint_plugin>"
)
add_dependencies(core_test valid_test_plugin bad_fingerprint_plugin)

include(GoogleTest)
gtest_discover_tests(smoke_test)
gtest_discover_tests(core_test)
