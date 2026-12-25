cmake_minimum_required(VERSION 3.16)

project(Finance LANGUAGES CXX)

add_library(finance
    src/cashflows/cashflow_vector.cpp
    src/configs/app_configs.cpp
    src/engine/operation.cpp
    src/engine/curve_operation.cpp
    src/rates/yield_term_structure.cpp
    src/time/date.cpp
    src/memory/allocation.cpp
    src/tensor/tensor.cpp
)

if(APPLE)
    enable_language(OBJCXX)
    target_compile_definitions(finance PRIVATE
        FINANCE_YEAR_KERNEL_PATH="${CMAKE_CURRENT_SOURCE_DIR}/include/time/year_fraction.metal"
        FINANCE_DISCOUNT_KERNEL_PATH="${CMAKE_CURRENT_SOURCE_DIR}/src/rates/discount_factors.metal"
    )
    target_sources(finance PRIVATE
        src/memory/metal_allocation.mm
        include/time/year_fraction_metal.mm
        src/rates/discount_factors_metal.mm
    )
    set_target_properties(finance PROPERTIES OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED YES)
    set_source_files_properties(
        src/rates/discount_factors_metal.mm
        src/memory/metal_allocation.mm
        include/time/year_fraction_metal.mm
        PROPERTIES COMPILE_OPTIONS "-fobjc-arc"
    )
    target_link_libraries(finance PRIVATE "-framework Metal" "-framework Foundation")
endif()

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
    tests/tensor_test/tensor_tests.cpp
    tests/term_structure_tests/basic_tests.cpp
)
target_link_libraries(config_tests PRIVATE finance GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(config_tests
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
