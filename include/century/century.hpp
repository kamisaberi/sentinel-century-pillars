#pragma once

#include "century/cartridge_dispatch.hpp"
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
    uint16_t         id;
    uint8_t          tier;
    Priority         priority;
    std::string_view code;
    std::string_view host_layer; // Strictly 5 flagship cartridges or core platform hosts
};

inline constexpr std::array<PillarMeta, 100> kPillarRegistry = {{
    {  1, 1, Priority::P0, "P01",  "blackbox-essential"},
    {  2, 3, Priority::P0, "P02",  "ics-guard"},
    {  3, 1, Priority::P0, "P03",  "blackbox-sentinel"},
    {  4, 2, Priority::P0, "P04",  "sentinel-nexus"},
    {  5, 0, Priority::P1, "P05",  "blackbox-sentinel"},
    {  6, 2, Priority::P1, "P06",  "blackbox-sentinel"},
    {  7, 2, Priority::P1, "P07",  "sentinel-nexus"},
    {  8, 0, Priority::P2, "P08",  "blackbox-essential"},
    {  9, 3, Priority::P1, "P09",  "blackbox-sentinel"},
    { 10, 0, Priority::P2, "P10",  "net-guard"},
    { 11, 1, Priority::P1, "P11",  "blackbox-essential"},
    { 12, 0, Priority::P3, "P12",  "net-guard"},
    { 13, 4, Priority::P2, "P13",  "ccsds-guard"},
    { 14, 4, Priority::P2, "P14",  "motion-guard"},
    { 15, 3, Priority::P1, "P15",  "blackbox-sentinel"},
    { 16, 4, Priority::P1, "P16",  "sentinel-nexus"},
    { 17, 4, Priority::P1, "P17",  "vision-guard"},
    { 18, 0, Priority::P2, "P18",  "vision-guard"},
    { 19, 4, Priority::P2, "P19",  "ccsds-guard"},
    { 20, 4, Priority::P2, "P20",  "ccsds-guard"},
    { 21, 3, Priority::P2, "P21",  "vision-guard"},
    { 22, 1, Priority::P2, "P22",  "ccsds-guard"},
    { 23, 4, Priority::P3, "P23",  "ics-guard"},
    { 24, 1, Priority::P3, "P24",  "ccsds-guard"},
    { 25, 2, Priority::P1, "P25",  "motion-guard"},
    { 26, 3, Priority::P2, "P26",  "ics-guard"},
    { 27, 0, Priority::P3, "P27",  "net-guard"},
    { 28, 3, Priority::P2, "P28",  "ccsds-guard"},
    { 29, 4, Priority::P2, "P29",  "ics-guard"},
    { 30, 4, Priority::P3, "P30",  "ccsds-guard"},
    { 31, 1, Priority::P1, "P31",  "ics-guard"},
    { 32, 4, Priority::P3, "P32",  "ccsds-guard"},
    { 33, 3, Priority::P3, "P33",  "motion-guard"},
    { 34, 0, Priority::P2, "P34",  "vision-guard"},
    { 35, 3, Priority::P3, "P35",  "ccsds-guard"},
    { 36, 0, Priority::P3, "P36",  "vision-guard"},
    { 37, 3, Priority::P2, "P37",  "ics-guard"},
    { 38, 2, Priority::P2, "P38",  "motion-guard"},
    { 39, 0, Priority::P3, "P39",  "net-guard"},
    { 40, 4, Priority::P3, "P40",  "ccsds-guard"},
    { 41, 4, Priority::P1, "P41",  "ics-guard"},
    { 42, 0, Priority::P3, "P42",  "ccsds-guard"},
    { 43, 1, Priority::P3, "P43",  "net-guard"},
    { 44, 3, Priority::P3, "P44",  "ccsds-guard"},
    { 45, 2, Priority::P2, "P45",  "sentinel-shamir-vault"},
    { 46, 4, Priority::P2, "P46",  "motion-guard"},
    { 47, 2, Priority::P3, "P47",  "motion-guard"},
    { 48, 3, Priority::P2, "P48",  "vision-guard"},
    { 49, 4, Priority::P2, "P49",  "ccsds-guard"},
    { 50, 3, Priority::P1, "P50",  "blackbox-sentinel"},
    { 51, 0, Priority::P3, "P51",  "net-guard"},
    { 52, 3, Priority::P3, "P52",  "ics-guard"},
    { 53, 1, Priority::P2, "P53",  "ics-guard"},
    { 54, 1, Priority::P3, "P54",  "ccsds-guard"},
    { 55, 3, Priority::P2, "P55",  "vision-guard"},
    { 56, 1, Priority::P2, "P56",  "ccsds-guard"},
    { 57, 0, Priority::P3, "P57",  "net-guard"},
    { 58, 2, Priority::P2, "P58",  "motion-guard"},
    { 59, 3, Priority::P3, "P59",  "ccsds-guard"},
    { 60, 1, Priority::P3, "P60",  "ics-guard"},
    { 61, 0, Priority::P3, "P61",  "net-guard"},
    { 62, 3, Priority::P3, "P62",  "ccsds-guard"},
    { 63, 3, Priority::P3, "P63",  "ccsds-guard"},
    { 64, 3, Priority::P2, "P64",  "vision-guard"},
    { 65, 1, Priority::P2, "P65",  "motion-guard"},
    { 66, 0, Priority::P3, "P66",  "ccsds-guard"},
    { 67, 1, Priority::P3, "P67",  "ics-guard"},
    { 68, 1, Priority::P2, "P68",  "ccsds-guard"},
    { 69, 0, Priority::P3, "P69",  "net-guard"},
    { 70, 0, Priority::P3, "P70",  "net-guard"},
    { 71, 0, Priority::P3, "P71",  "net-guard"},
    { 72, 0, Priority::P3, "P72",  "ccsds-guard"},
    { 73, 0, Priority::P3, "P73",  "net-guard"},
    { 74, 4, Priority::P3, "P74",  "ics-guard"},
    { 75, 1, Priority::P3, "P75",  "ics-guard"},
    { 76, 1, Priority::P3, "P76",  "ics-guard"},
    { 77, 1, Priority::P3, "P77",  "ics-guard"},
    { 78, 3, Priority::P2, "P78",  "ics-guard"},
    { 79, 4, Priority::P3, "P79",  "ccsds-guard"},
    { 80, 4, Priority::P3, "P80",  "ccsds-guard"},
    { 81, 4, Priority::P3, "P81",  "ccsds-guard"},
    { 82, 4, Priority::P3, "P82",  "ccsds-guard"},
    { 83, 4, Priority::P3, "P83",  "ccsds-guard"},
    { 84, 2, Priority::P3, "P84",  "motion-guard"},
    { 85, 2, Priority::P2, "P85",  "motion-guard"},
    { 86, 2, Priority::P2, "P86",  "motion-guard"},
    { 87, 2, Priority::P2, "P87",  "motion-guard"},
    { 88, 4, Priority::P3, "P88",  "motion-guard"},
    { 89, 1, Priority::P3, "P89",  "motion-guard"},
    { 90, 4, Priority::P2, "P90",  "vision-guard"},
    { 91, 4, Priority::P2, "P91",  "ics-guard"},
    { 92, 4, Priority::P2, "P92",  "vision-guard"},
    { 93, 4, Priority::P2, "P93",  "ics-guard"},
    { 94, 3, Priority::P2, "P94",  "vision-guard"},
    { 95, 2, Priority::P2, "P95",  "vision-guard"},
    { 96, 2, Priority::P2, "P96",  "vision-guard"},
    { 97, 0, Priority::P3, "P97",  "net-guard"},
    { 98, 1, Priority::P2, "P98",  "vision-guard"},
    { 99, 1, Priority::P3, "P99",  "net-guard"},
    {100, 2, Priority::P1, "P100", "blackbox-sentinel"}
}};

constexpr size_t count_pillars_in_tier(uint8_t tier) noexcept {
    size_t n = 0;
    for (const auto& p : kPillarRegistry) if (p.tier == tier) ++n;
    return n;
}

constexpr size_t count_pillars_for_host(std::string_view host) noexcept {
    size_t n = 0;
    for (const auto& p : kPillarRegistry) if (p.host_layer == host) ++n;
    return n;
}

static_assert(kPillarRegistry.size() == 100);
static_assert(count_pillars_in_tier(0) == 20 && count_pillars_in_tier(1) == 20 &&
              count_pillars_in_tier(2) == 15 && count_pillars_in_tier(3) == 20 &&
              count_pillars_in_tier(4) == 25);
static_assert(count_pillars_for_host("ics-guard") == 18);
static_assert(count_pillars_for_host("ccsds-guard") == 26);
static_assert(count_pillars_for_host("net-guard") == 14);
static_assert(count_pillars_for_host("motion-guard") == 14);
static_assert(count_pillars_for_host("vision-guard") == 14);

} // namespace sentinel::century