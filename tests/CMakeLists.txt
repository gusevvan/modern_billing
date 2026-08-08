find_package(GTest REQUIRED)

add_executable(smoke_test smoke_test.cpp)
target_link_libraries(smoke_test PRIVATE project_options GTest::gtest GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(smoke_test)
