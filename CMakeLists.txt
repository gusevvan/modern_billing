cmake_minimum_required(VERSION 3.28)
project(billing CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Plugins are dlopen()-loaded .so's; anything statically linked into them (billing_sdk,
# billing_core) must be position-independent too.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)

add_library(project_options INTERFACE)
target_compile_options(project_options INTERFACE -Wall -Wextra -Wpedantic)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # explicit for older GCC; harmless no-op where -std=c++20 already implies it
    target_compile_options(project_options INTERFACE -fcoroutines)
endif()

if(ENABLE_ASAN)
    target_compile_options(project_options INTERFACE -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(project_options INTERFACE -fsanitize=address)
endif()

if(ENABLE_UBSAN)
    target_compile_options(project_options INTERFACE -fsanitize=undefined -fno-omit-frame-pointer)
    target_link_options(project_options INTERFACE -fsanitize=undefined)
endif()

if(ENABLE_TSAN)
    if(ENABLE_ASAN)
        message(FATAL_ERROR "ThreadSanitizer cannot be combined with AddressSanitizer in the same build")
    endif()
    target_compile_options(project_options INTERFACE -fsanitize=thread -fno-omit-frame-pointer)
    target_link_options(project_options INTERFACE -fsanitize=thread)
endif()

find_package(Boost REQUIRED CONFIG)

# ABI fingerprint (ADR-0003 / core-implementation-plan.md section 5): a build-time constant
# derived from everything that must match bitwise between the core and every plugin sharing its
# process — compiler identity, Boost version, and ABI-relevant build flags (sanitizers included,
# since an asan_ubsan plugin must never load into a release core or vice versa). PluginLoader
# compares this against each plugin's own billing_abi_fingerprint() before trusting it.
set(BILLING_ABI_FINGERPRINT_INPUT
    "${CMAKE_CXX_COMPILER_ID}|${CMAKE_CXX_COMPILER_VERSION}|Boost-${Boost_VERSION}|\
CXX_STD=${CMAKE_CXX_STANDARD}|ASAN=${ENABLE_ASAN}|UBSAN=${ENABLE_UBSAN}|TSAN=${ENABLE_TSAN}"
)
string(SHA256 BILLING_ABI_FINGERPRINT_HASH "${BILLING_ABI_FINGERPRINT_INPUT}")
string(SUBSTRING "${BILLING_ABI_FINGERPRINT_HASH}" 0 16 BILLING_ABI_FINGERPRINT_HEX)

add_subdirectory(sdk)
add_subdirectory(core)

enable_testing()
add_subdirectory(tests)
