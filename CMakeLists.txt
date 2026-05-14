cmake_minimum_required(VERSION 4.2)

set(CMAKE_PROJECT_TOP_LEVEL_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/cmake/conan.cmake)
project(gemini_orderbook)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(spdlog REQUIRED)
find_package(GTest REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(Boost REQUIRED)
find_package(OpenSSL REQUIRED)

include_directories(${CMAKE_SOURCE_DIR}/include)

file(GLOB_RECURSE ORDERBOOK_SOURCES
        "${CMAKE_SOURCE_DIR}/src/*.cpp"
        "${CMAKE_SOURCE_DIR}/include/*.hpp"
)

add_library(ob_lib ${ORDERBOOK_SOURCES})

target_link_libraries(ob_lib PUBLIC
        spdlog::spdlog
        nlohmann_json::nlohmann_json
        Boost::boost
        OpenSSL::SSL
        OpenSSL::Crypto
)

add_executable(ob main.cpp)

target_link_libraries(ob PRIVATE ob_lib)
# Unit Tests
enable_testing()

file(GLOB TEST_SOURCES tests/*.cpp)
add_executable(ob_tests ${TEST_SOURCES})
target_link_libraries(ob_tests PRIVATE ob_lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(ob_tests)
