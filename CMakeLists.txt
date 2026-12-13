cmake_minimum_required(VERSION 3.16)

project(Finance LANGUAGES CXX)

add_library(finance
    src/configs/app_configs.cpp
    src/time/day_counter.cpp
    src/time/date.cpp
)

target_compile_options(finance PRIVATE -Werror=unused-result)

target_include_directories(finance PUBLIC include)
target_compile_features(finance PUBLIC cxx_std_20)


find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(finance PRIVATE nlohmann_json::nlohmann_json)


enable_testing()
find_package(GTest CONFIG REQUIRED)

add_executable(config_tests
    tests/config_test.cpp
    tests/time_test.cpp
)
target_link_libraries(config_tests PRIVATE finance GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(config_tests
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
