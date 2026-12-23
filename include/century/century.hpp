#pragma once

#include "century/frontier_f1_f14.hpp"
#include "century/tier0_extreme_physics.hpp"
#include "century/tier1_kernel_propulsion.hpp"
#include "century/tier2_trust_transit_fab.hpp"
#include "century/tier3_formal_planetary_bio.hpp"
#include "century/tier4_planetary_infra.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace sentinel::century {

enum class Priority : uint8_t { P0 = 0, P1 = 1, P2 = 2, P3 = 3 };

struct PillarMeta {
    uint16_t         id;         // 1..100
    uint8_t          tier;       // 0..4
    Priority         priority;
    std::string_view code;
    std::string_view host_layer; // Live host repo/cartridge or "century-sdk"
};

inline constexpr std::array<PillarMeta, 100> kPillarRegistry = {{
    {  1, 1, Priority::P0, "P01", "blackbox-essential"},
    {  2, 3, Priority::P0, "P02", "ics-guard"},
    {  3, 1, Priority::P0, "P03", "blackbox-sentinel"},
    {  4, 2, Priority::P0, "P04", "sentinel-nexus"},
    {  5, 0, Priority::P1, "P05", "century-sdk"},
    {  6, 2, Priority::P1, "P06", "century-sdk"},
    {  7, 2, Priority::P1, "P07", "century-sdk"},
    {  8, 0, Priority::P2, "P08", "century-sdk"},
    {  9, 3, Priority::P1, "P09", "century-sdk"},
    { 10, 0, Priority::P2, "P10", "century-sdk"},
    { 11, 1, Priority::P1, "P11", "century-sdk"},
    { 12, 0, Priority::P3, "P12", "century-sdk"},
    { 13, 4, Priority::P2, "P13", "century-sdk"},
    { 14, 4, Priority::P2, "P14", "century-sdk"},
    { 15, 3, Priority::P1, "P15", "century-sdk"},
    { 16, 4, Priority::P1, "P16", "century-sdk"},
    { 17, 4, Priority::P1, "P17", "century-sdk"},
    { 18, 0, Priority::P2, "P18", "century-sdk"},
    { 19, 4, Priority::P2, "P19", "century-sdk"},
    { 20, 4, Priority::P2, "P20", "century-sdk"},
    { 21, 3, Priority::P2, "P21", "century-sdk"},
    { 22, 1, Priority::P2, "P22", "century-sdk"},
    { 23, 4, Priority::P3, "P23", "century-sdk"},
    { 24, 1, Priority::P3, "P24", "century-sdk"},
    { 25, 2, Priority::P1, "P25", "century-sdk"},
    { 26, 3, Priority::P2, "P26", "century-sdk"},
    { 27, 0, Priority::P3, "P27", "century-sdk"},
    { 28, 3, Priority::P2, "P28", "century-sdk"},
    { 29, 4, Priority::P2, "P29", "century-sdk"},
    { 30, 4, Priority::P3, "P30", "century-sdk"},
    { 31, 1, Priority::P1, "P31", "cartridge:grid_hvdc"},
    { 32, 4, Priority::P3, "P32", "century-sdk"},
    { 33, 3, Priority::P3, "P33", "century-sdk"},
    { 34, 0, Priority::P2, "P34", "century-sdk"},
    { 35, 3, Priority::P3, "P35", "century-sdk"},
    { 36, 0, Priority::P3, "P36", "century-sdk"},
    { 37, 3, Priority::P2, "P37", "century-sdk"},
    { 38, 2, Priority::P2, "P38", "century-sdk"},
    { 39, 0, Priority::P3, "P39", "century-sdk"},
    { 40, 4, Priority::P3, "P40", "century-sdk"},
    { 41, 4, Priority::P1, "P41", "cartridge:grid_hvdc"},
    { 42, 0, Priority::P3, "P42", "century-sdk"},
    { 43, 1, Priority::P3, "P43", "century-sdk"},
    { 44, 3, Priority::P3, "P44", "century-sdk"},
    { 45, 2, Priority::P2, "P45", "sentinel-shamir-vault"},
    { 46, 4, Priority::P2, "P46", "century-sdk"},
    { 47, 2, Priority::P3, "P47", "century-sdk"},
    { 48, 3, Priority::P2, "P48", "century-sdk"},
    { 49, 4, Priority::P2, "P49", "century-sdk"},
    { 50, 3, Priority::P1, "P50", "century-sdk"},
    { 51, 0, Priority::P3, "P51", "century-sdk"},
    { 52, 3, Priority::P3, "P52", "century-sdk"},
    { 53, 1, Priority::P2, "P53", "century-sdk"},
    { 54, 1, Priority::P3, "P54", "century-sdk"},
    { 55, 3, Priority::P2, "P55", "century-sdk"},
    { 56, 1, Priority::P2, "P56", "century-sdk"},
    { 57, 0, Priority::P3, "P57", "century-sdk"},
    { 58, 2, Priority::P2, "P58", "century-sdk"},
    { 59, 3, Priority::P3, "P59", "century-sdk"},
    { 60, 1, Priority::P3, "P60", "century-sdk"},
    { 61, 0, Priority::P3, "P61", "century-sdk"},
    { 62, 3, Priority::P3, "P62", "century-sdk"},
    { 63, 3, Priority::P3, "P63", "century-sdk"},
    { 64, 3, Priority::P2, "P64", "century-sdk"},
    { 65, 1, Priority::P2, "P65", "century-sdk"},
    { 66, 0, Priority::P3, "P66", "century-sdk"},
    { 67, 1, Priority::P3, "P67", "century-sdk"},
    { 68, 1, Priority::P2, "P68", "century-sdk"},
    { 69, 0, Priority::P3, "P69", "century-sdk"},
    { 70, 0, Priority::P3, "P70", "century-sdk"},
    { 71, 0, Priority::P3, "P71", "century-sdk"},
    { 72, 0, Priority::P3, "P72", "century-sdk"},
    { 73, 0, Priority::P3, "P73", "century-sdk"},
    { 74, 4, Priority::P3, "P74", "century-sdk"},
    { 75, 1, Priority::P3, "P75", "century-sdk"},
    { 76, 1, Priority::P3, "P76", "century-sdk"},
    { 77, 1, Priority::P3, "P77", "century-sdk"},
    { 78, 3, Priority::P2, "P78", "century-sdk"},
    { 79, 4, Priority::P3, "P79", "century-sdk"},
    { 80, 4, Priority::P3, "P80", "century-sdk"},
    { 81, 4, Priority::P3, "P81", "century-sdk"},
    { 82, 4, Priority::P3, "P82", "century-sdk"},
    { 83, 4, Priority::P3, "P83", "century-sdk"},
    { 84, 2, Priority::P3, "P84", "century-sdk"},
    { 85, 2, Priority::P2, "P85", "century-sdk"},
    { 86, 2, Priority::P2, "P86", "century-sdk"},
    { 87, 2, Priority::P2, "P87", "century-sdk"},
    { 88, 4, Priority::P3, "P88", "century-sdk"},
    { 89, 1, Priority::P3, "P89", "century-sdk"},
    { 90, 4, Priority::P2, "P90", "century-sdk"},
    { 91, 4, Priority::P2, "P91", "century-sdk"},
    { 92, 4, Priority::P2, "P92", "century-sdk"},
    { 93, 4, Priority::P2, "P93", "century-sdk"},
    { 94, 3, Priority::P2, "P94", "century-sdk"},
    { 95, 2, Priority::P2, "P95", "century-sdk"},
    { 96, 2, Priority::P2, "P96", "century-sdk"},
    { 97, 0, Priority::P3, "P97", "century-sdk"},
    { 98, 1, Priority::P2, "P98", "century-sdk"},
    { 99, 1, Priority::P3, "P99", "century-sdk"},
    {100, 2, Priority::P1, "P100", "century-sdk"}
}};

constexpr size_t count_pillars_in_tier(uint8_t tier) noexcept {
    size_t n = 0;
    for (const auto& p : kPillarRegistry) {
        if (p.tier == tier) ++n;
    }
    return n;
}

static_assert(kPillarRegistry.size() == 100, "Must contain all 100 Grand Strategic Pillars.");
static_assert(count_pillars_in_tier(0) == 20, "Tier 0 must have 20 pillars.");
static_assert(count_pillars_in_tier(1) == 20, "Tier 1 must have 20 pillars.");
static_assert(count_pillars_in_tier(2) == 15, "Tier 2 must have 15 pillars.");
static_assert(count_pillars_in_tier(3) == 20, "Tier 3 must have 20 pillars.");
static_assert(count_pillars_in_tier(4) == 25, "Tier 4 must have 25 pillars.");

} // namespace sentinel::century