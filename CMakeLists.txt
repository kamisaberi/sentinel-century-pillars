cmake_minimum_required(VERSION 3.20)
project(sentinel_century_pillars VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-O3 -Wall -Wextra -Wpedantic -Werror)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(OpenSSL REQUIRED)

add_library(sentinel_century_pillars INTERFACE)
add_library(SentinelCenturyPillars::sentinel_century_pillars ALIAS sentinel_century_pillars)
target_compile_features(sentinel_century_pillars INTERFACE cxx_std_20)
target_include_directories(sentinel_century_pillars INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(sentinel_century_pillars INTERFACE OpenSSL::Crypto)

# L2/L3 Pillar P45 Sovereign Vault CLI
add_executable(sentinel-shamir-vault tools/shamir_vault_main.cpp)
target_link_libraries(sentinel-shamir-vault PRIVATE sentinel_century_pillars)

enable_testing()

add_executable(test_tier0_pillars tests/test_tier0_pillars.cpp)
target_link_libraries(test_tier0_pillars PRIVATE sentinel_century_pillars)
add_test(NAME TestTier0Pillars COMMAND test_tier0_pillars)

add_executable(test_tier1_pillars tests/test_tier1_pillars.cpp)
target_link_libraries(test_tier1_pillars PRIVATE sentinel_century_pillars)
add_test(NAME TestTier1Pillars COMMAND test_tier1_pillars)

add_executable(test_tier2_pillars tests/test_tier2_pillars.cpp)
target_link_libraries(test_tier2_pillars PRIVATE sentinel_century_pillars)
add_test(NAME TestTier2Pillars COMMAND test_tier2_pillars)

add_executable(test_tier3_tier4_frontier tests/test_tier3_tier4_frontier.cpp)
target_link_libraries(test_tier3_tier4_frontier PRIVATE sentinel_century_pillars)
add_test(NAME TestTier3Tier4Frontier COMMAND test_tier3_tier4_frontier)

add_executable(test_p45_vault tests/test_p45_vault.cpp)
target_link_libraries(test_p45_vault PRIVATE sentinel_century_pillars)
add_test(NAME TestP45ShamirVault COMMAND test_p45_vault)

# Ecosystem SDK installation & CMake/pkg-config exports
install(TARGETS sentinel_century_pillars sentinel-shamir-vault
    EXPORT SentinelCenturyPillarsTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/century DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

set(CONFIG_INSTALL_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/SentinelCenturyPillars)
configure_package_config_file(
    cmake/SentinelCenturyPillarsConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/SentinelCenturyPillarsConfig.cmake
    INSTALL_DESTINATION ${CONFIG_INSTALL_DIR}
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/SentinelCenturyPillarsConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/SentinelCenturyPillarsConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/SentinelCenturyPillarsConfigVersion.cmake
    DESTINATION ${CONFIG_INSTALL_DIR}
)
install(EXPORT SentinelCenturyPillarsTargets
    FILE SentinelCenturyPillarsTargets.cmake
    NAMESPACE SentinelCenturyPillars::
    DESTINATION ${CONFIG_INSTALL_DIR}
)

configure_file(
    cmake/sentinel_century_pillars.pc.in
    ${CMAKE_CURRENT_BINARY_DIR}/sentinel_century_pillars.pc
    @ONLY
)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/sentinel_century_pillars.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)