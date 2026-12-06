cmake_minimum_required(VERSION 3.16)

project(Finance LANGUAGES CXX)

add_library(finance
    src/configs/app_configs.cpp
)

target_include_directories(finance PUBLIC include)
target_compile_features(finance PUBLIC cxx_std_20)


find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(finance PRIVATE nlohmann_json::nlohmann_json)