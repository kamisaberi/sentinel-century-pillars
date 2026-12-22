cmake_minimum_required(VERSION 3.20)
project(sentinel_century_pillars VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-O3 -Wall -Wextra -Wpedantic -Werror)
endif()

find_package(OpenSSL REQUIRED)

add_library(sentinel_century_pillars INTERFACE)
target_include_directories(sentinel_century_pillars INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

enable_testing()

add_executable(test_tier0_pillars tests/test_tier0_pillars.cpp)
target_link_libraries(test_tier0_pillars PRIVATE sentinel_century_pillars)
add_test(NAME TestTier0Pillars COMMAND test_tier0_pillars)

add_executable(test_tier1_pillars tests/test_tier1_pillars.cpp)
target_link_libraries(test_tier1_pillars PRIVATE sentinel_century_pillars)
add_test(NAME TestTier1Pillars COMMAND test_tier1_pillars)

add_executable(test_tier2_pillars tests/test_tier2_pillars.cpp)
target_link_libraries(test_tier2_pillars PRIVATE sentinel_century_pillars OpenSSL::Crypto)
add_test(NAME TestTier2Pillars COMMAND test_tier2_pillars)

add_executable(test_tier3_tier4_frontier tests/test_tier3_tier4_frontier.cpp)
target_link_libraries(test_tier3_tier4_frontier PRIVATE sentinel_century_pillars)
add_test(NAME TestTier3Tier4Frontier COMMAND test_tier3_tier4_frontier)