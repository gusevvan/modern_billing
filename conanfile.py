from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMakeDeps, cmake_layout


class BillingConan(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps"
    # header_only: T0 only needs boost::asio's coroutine-based awaitable<>, which is header-only
    # under C++20 (no linked boost_system required). Avoids a full Boost b2 source build.
    default_options = {"boost/*:header_only": True}

    def requirements(self):
        self.requires("gtest/1.15.0")
        self.requires("boost/1.87.0")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.generate()
