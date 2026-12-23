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
    std::string_view host_layer; // Exact live host repo, CLI, or installed Cartridge
};

inline constexpr std::array<PillarMeta, 100> kPillarRegistry = {{
    {  1, 1, Priority::P0, "P01",  "blackbox-essential"},
    {  2, 3, Priority::P0, "P02",  "ics-guard"},
    {  3, 1, Priority::P0, "P03",  "blackbox-sentinel"},
    {  4, 2, Priority::P0, "P04",  "sentinel-nexus"},
    {  5, 0, Priority::P1, "P05",  "cartridge:telecom_quantum"},
    {  6, 2, Priority::P1, "P06",  "cartridge:core_trust_formal"},
    {  7, 2, Priority::P1, "P07",  "cartridge:core_trust_formal"},
    {  8, 0, Priority::P2, "P08",  "cartridge:telecom_quantum"},
    {  9, 3, Priority::P1, "P09",  "cartridge:core_trust_formal"},
    { 10, 0, Priority::P2, "P10",  "cartridge:telecom_quantum"},
    { 11, 1, Priority::P1, "P11",  "cartridge:core_trust_formal"},
    { 12, 0, Priority::P3, "P12",  "cartridge:telecom_quantum"},
    { 13, 4, Priority::P2, "P13",  "cartridge:aerospace_orbital"},
    { 14, 4, Priority::P2, "P14",  "cartridge:bio_water_fab"},
    { 15, 3, Priority::P1, "P15",  "cartridge:core_trust_formal"},
    { 16, 4, Priority::P1, "P16",  "cartridge:core_trust_formal"},
    { 17, 4, Priority::P1, "P17",  "cartridge:bio_water_fab"},
    { 18, 0, Priority::P2, "P18",  "cartridge:bio_water_fab"},
    { 19, 4, Priority::P2, "P19",  "cartridge:aerospace_orbital"},
    { 20, 4, Priority::P2, "P20",  "cartridge:aerospace_orbital"},
    { 21, 3, Priority::P2, "P21",  "cartridge:bio_water_fab"},
    { 22, 1, Priority::P2, "P22",  "cartridge:telecom_quantum"},
    { 23, 4, Priority::P3, "P23",  "cartridge:energy_nuclear"},
    { 24, 1, Priority::P3, "P24",  "cartridge:aerospace_orbital"},
    { 25, 2, Priority::P1, "P25",  "cartridge:robotics_transit"},
    { 26, 3, Priority::P2, "P26",  "cartridge:bio_water_fab"},
    { 27, 0, Priority::P3, "P27",  "cartridge:telecom_quantum"},
    { 28, 3, Priority::P2, "P28",  "cartridge:aerospace_orbital"},
    { 29, 4, Priority::P2, "P29",  "cartridge:bio_water_fab"},
    { 30, 4, Priority::P3, "P30",  "cartridge:aerospace_orbital"},
    { 31, 1, Priority::P1, "P31",  "cartridge:grid_hvdc"},
    { 32, 4, Priority::P3, "P32",  "cartridge:aerospace_orbital"},
    { 33, 3, Priority::P3, "P33",  "cartridge:bio_water_fab"},
    { 34, 0, Priority::P2, "P34",  "cartridge:bio_water_fab"},
    { 35, 3, Priority::P3, "P35",  "cartridge:aerospace_orbital"},
    { 36, 0, Priority::P3, "P36",  "cartridge:bio_water_fab"},
    { 37, 3, Priority::P2, "P37",  "cartridge:energy_nuclear"},
    { 38, 2, Priority::P2, "P38",  "cartridge:robotics_transit"},
    { 39, 0, Priority::P3, "P39",  "cartridge:telecom_quantum"},
    { 40, 4, Priority::P3, "P40",  "cartridge:aerospace_orbital"},
    { 41, 4, Priority::P1, "P41",  "cartridge:grid_hvdc"},
    { 42, 0, Priority::P3, "P42",  "cartridge:telecom_quantum"},
    { 43, 1, Priority::P3, "P43",  "cartridge:telecom_quantum"},
    { 44, 3, Priority::P3, "P44",  "cartridge:aerospace_orbital"},
    { 45, 2, Priority::P2, "P45",  "sentinel-shamir-vault"},
    { 46, 4, Priority::P2, "P46",  "cartridge:robotics_transit"},
    { 47, 2, Priority::P3, "P47",  "cartridge:robotics_transit"},
    { 48, 3, Priority::P2, "P48",  "cartridge:bio_water_fab"},
    { 49, 4, Priority::P2, "P49",  "cartridge:aerospace_orbital"},
    { 50, 3, Priority::P1, "P50",  "cartridge:core_trust_formal"},
    { 51, 0, Priority::P3, "P51",  "cartridge:telecom_quantum"},
    { 52, 3, Priority::P3, "P52",  "cartridge:energy_nuclear"},
    { 53, 1, Priority::P2, "P53",  "cartridge:energy_nuclear"},
    { 54, 1, Priority::P3, "P54",  "cartridge:aerospace_orbital"},
    { 55, 3, Priority::P2, "P55",  "cartridge:bio_water_fab"},
    { 56, 1, Priority::P2, "P56",  "cartridge:aerospace_orbital"},
    { 57, 0, Priority::P3, "P57",  "cartridge:telecom_quantum"},
    { 58, 2, Priority::P2, "P58",  "cartridge:robotics_transit"},
    { 59, 3, Priority::P3, "P59",  "cartridge:aerospace_orbital"},
    { 60, 1, Priority::P3, "P60",  "cartridge:energy_nuclear"},
    { 61, 0, Priority::P3, "P61",  "cartridge:telecom_quantum"},
    { 62, 3, Priority::P3, "P62",  "cartridge:aerospace_orbital"},
    { 63, 3, Priority::P3, "P63",  "cartridge:aerospace_orbital"},
    { 64, 3, Priority::P2, "P64",  "cartridge:bio_water_fab"},
    { 65, 1, Priority::P2, "P65",  "cartridge:robotics_transit"},
    { 66, 0, Priority::P3, "P66",  "cartridge:telecom_quantum"},
    { 67, 1, Priority::P3, "P67",  "cartridge:energy_nuclear"},
    { 68, 1, Priority::P2, "P68",  "cartridge:telecom_quantum"},
    { 69, 0, Priority::P3, "P69",  "cartridge:telecom_quantum"},
    { 70, 0, Priority::P3, "P70",  "cartridge:telecom_quantum"},
    { 71, 0, Priority::P3, "P71",  "cartridge:telecom_quantum"},
    { 72, 0, Priority::P3, "P72",  "cartridge:telecom_quantum"},
    { 73, 0, Priority::P3, "P73",  "cartridge:telecom_quantum"},
    { 74, 4, Priority::P3, "P74",  "cartridge:energy_nuclear"},
    { 75, 1, Priority::P3, "P75",  "cartridge:energy_nuclear"},
    { 76, 1, Priority::P3, "P76",  "cartridge:energy_nuclear"},
    { 77, 1, Priority::P3, "P77",  "cartridge:energy_nuclear"},
    { 78, 3, Priority::P2, "P78",  "cartridge:energy_nuclear"},
    { 79, 4, Priority::P3, "P79",  "cartridge:aerospace_orbital"},
    { 80, 4, Priority::P3, "P80",  "cartridge:aerospace_orbital"},
    { 81, 4, Priority::P3, "P81",  "cartridge:aerospace_orbital"},
    { 82, 4, Priority::P3, "P82",  "cartridge:aerospace_orbital"},
    { 83, 4, Priority::P3, "P83",  "cartridge:aerospace_orbital"},
    { 84, 2, Priority::P3, "P84",  "cartridge:robotics_transit"},
    { 85, 2, Priority::P2, "P85",  "cartridge:robotics_transit"},
    { 86, 2, Priority::P2, "P86",  "cartridge:robotics_transit"},
    { 87, 2, Priority::P2, "P87",  "cartridge:robotics_transit"},
    { 88, 4, Priority::P3, "P88",  "cartridge:robotics_transit"},
    { 89, 1, Priority::P3, "P89",  "cartridge:robotics_transit"},
    { 90, 4, Priority::P2, "P90",  "cartridge:bio_water_fab"},
    { 91, 4, Priority::P2, "P91",  "cartridge:bio_water_fab"},
    { 92, 4, Priority::P2, "P92",  "cartridge:bio_water_fab"},
    { 93, 4, Priority::P2, "P93",  "cartridge:bio_water_fab"},
    { 94, 3, Priority::P2, "P94",  "cartridge:bio_water_fab"},
    { 95, 2, Priority::P2, "P95",  "cartridge:bio_water_fab"},
    { 96, 2, Priority::P2, "P96",  "cartridge:bio_water_fab"},
    { 97, 0, Priority::P3, "P97",  "cartridge:telecom_quantum"},
    { 98, 1, Priority::P2, "P98",  "cartridge:bio_water_fab"},
    { 99, 1, Priority::P3, "P99",  "cartridge:telecom_quantum"},
    {100, 2, Priority::P1, "P100", "cartridge:core_trust_formal"}
}};

constexpr size_t count_pillars_in_tier(uint8_t tier) noexcept {
    size_t n = 0;
    for (const auto& p : kPillarRegistry) {
        if (p.tier == tier) ++n;
    }
    return n;
}

constexpr size_t count_live_hosted_pillars() noexcept {
    size_t n = 0;
    for (const auto& p : kPillarRegistry) {
        if (p.host_layer != "century-sdk") ++n;
    }
    return n;
}

static_assert(kPillarRegistry.size() == 100, "Must contain all 100 Grand Strategic Pillars.");
static_assert(count_pillars_in_tier(0) == 20, "Tier 0 must have 20 pillars.");
static_assert(count_pillars_in_tier(1) == 20, "Tier 1 must have 20 pillars.");
static_assert(count_pillars_in_tier(2) == 15, "Tier 2 must have 15 pillars.");
static_assert(count_pillars_in_tier(3) == 20, "Tier 3 must have 20 pillars.");
static_assert(count_pillars_in_tier(4) == 25, "Tier 4 must have 25 pillars.");
static_assert(count_live_hosted_pillars() == 100, "All 100 Pillars must map to a live host or installed Cartridge.");

} // namespace sentinel::century