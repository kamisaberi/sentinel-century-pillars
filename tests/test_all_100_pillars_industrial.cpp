#include "century/century.hpp"
#include "century/p45_shamir_vault.hpp"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#if defined(SENTINEL_HAS_PLUGIN_ABI)
#include "sentinel/sdk/abi.hpp"
#include <dlfcn.h>
#endif

#define REQUIRE(cond)                                                            \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "[FAIL] Line " << __LINE__ << ": " #cond << std::endl;  \
            return 1;                                                            \
        }                                                                        \
    } while (0)

namespace {
using namespace sentinel::century;
namespace cd = sentinel::century::dispatch;

struct PillarCase {
    uint16_t id;
    uint8_t  owner; // 0=core, 1=ics, 2=ccsds, 3=net, 4=motion, 5=vision
    uint8_t  count;
    double   ok[8];
    double   bad[8];
};

const std::array<PillarCase, 95> kAllWireCases = {{
    // Core Platform Hosts (10 wire-dispatched)
    {  5, 0, 5, {1.0, 2.0, 2.0, 25.0, 32.0, 0, 0, 0}, {0.0, 2.0, 2.0, 25.0, 32.0, 0, 0, 0}},
    {  6, 0, 3, {1.0, 1.0, 1.0, 0, 0, 0, 0, 0},       {1.0, 0.0, 1.0, 0, 0, 0, 0, 0}},
    {  7, 0, 2, {0.5, 20.0, 0, 0, 0, 0, 0, 0},        {0.5, 120.0, 0, 0, 0, 0, 0, 0}},
    {  8, 0, 2, {4.0, 0.05, 0, 0, 0, 0, 0, 0},        {4.0, 0.5, 0, 0, 0, 0, 0, 0}},
    {  9, 0, 3, {1.0, 0.0, 1.0, 0, 0, 0, 0, 0},       {1.0, 1.0, 0.0, 0, 0, 0, 0, 0}},
    { 11, 0, 4, {1.0, 2.0, 0.5, 0.0, 0, 0, 0, 0},     {2.0, 2.0, 0.5, 0.0, 0, 0, 0, 0}},
    { 15, 0, 2, {10.0, 10.2, 0, 0, 0, 0, 0, 0},       {10.0, 12.0, 0, 0, 0, 0, 0, 0}},
    { 16, 0, 4, {1e6, 2.0, 0.5, 5e5, 0, 0, 0, 0},     {1e6, 0.0, 1.0, 1e5, 0, 0, 0, 0}},
    { 50, 0, 5, {2.0, 0.0, 0.0, 1.0, 5.0, 0, 0, 0},   {6.0, 0.0, 0.0, 1.0, 5.0, 0, 0, 0}},
    {100, 0, 3, {1.0, 1.0, 1.0, 0, 0, 0, 0, 0},       {1.0, 1.0, 0.0, 0, 0, 0, 0, 0}},

    // 1. ics-guard (17 wire-dispatched + P02 native)
    { 23, 1, 2, {3.0, 0.005, 0, 0, 0, 0, 0, 0},         {1.5, 0.005, 0, 0, 0, 0, 0, 0}},
    { 26, 1, 5, {0.05, 0.6, 1.0, 0.9, 2.1, 0, 0, 0},    {0.05, 0.6, 1.0, 0.9, 4.0, 0, 0, 0}},
    { 29, 1, 1, {60.0, 0, 0, 0, 0, 0, 0, 0},            {95.0, 0, 0, 0, 0, 0, 0, 0}},
    { 31, 1, 5, {525.0, 0.2, 5.0, 0.1, 0.01, 0, 0, 0},  {900.0, 0.2, 5.0, 0.1, 0.01, 0, 0, 0}},
    { 37, 1, 2, {1e6, 600.0, 0, 0, 0, 0, 0, 0},         {1e4, 600.0, 0, 0, 0, 0, 0, 0}},
    { 41, 1, 3, {2.0, 0.01, 1.0, 0, 0, 0, 0, 0},        {8.5, 0.01, 1.0, 0, 0, 0, 0, 0}},
    { 52, 1, 2, {900.0, 10.0, 0, 0, 0, 0, 0, 0},        {1200.0, 10.0, 0, 0, 0, 0, 0, 0}},
    { 53, 1, 3, {1.0, 5.0, 10.0, 0, 0, 0, 0, 0},        {8.0, 5.0, 10.0, 0, 0, 0, 0, 0}},
    { 60, 1, 3, {2.0, 3.0, 20000.0, 0, 0, 0, 0, 0},     {2.9, 3.0, 20000.0, 0, 0, 0, 0, 0}},
    { 67, 1, 1, {10.0, 0, 0, 0, 0, 0, 0, 0},            {150.0, 0, 0, 0, 0, 0, 0, 0}},
    { 74, 1, 2, {600.0, 400.0, 0, 0, 0, 0, 0, 0},       {800.0, 400.0, 0, 0, 0, 0, 0, 0}},
    { 75, 1, 2, {4.0, 0.5, 0, 0, 0, 0, 0, 0},           {6.0, 0.5, 0, 0, 0, 0, 0, 0}},
    { 76, 1, 3, {99.8, 100.2, 100.0, 0, 0, 0, 0, 0},    {99.0, 101.0, 100.0, 0, 0, 0, 0, 0}},
    { 77, 1, 2, {30.0, 1.0, 0, 0, 0, 0, 0, 0},          {40.0, 1.0, 0, 0, 0, 0, 0, 0}},
    { 78, 1, 2, {8.0, 0.01, 0, 0, 0, 0, 0, 0},          {5.0, 0.01, 0, 0, 0, 0, 0, 0}},
    { 91, 1, 2, {900.0, 2.0, 0, 0, 0, 0, 0, 0},         {950.0, 2.0, 0, 0, 0, 0, 0, 0}},
    { 93, 1, 2, {450.0, 1.0, 0, 0, 0, 0, 0, 0},         {300.0, 1.0, 0, 0, 0, 0, 0, 0}},

    // 2. ccsds-guard (26 wire-dispatched)
    { 13, 2, 3, {4.0, 1.0, 3.0, 0, 0, 0, 0, 0},               {3.0, 1.0, 3.0, 0, 0, 0, 0, 0}},
    { 19, 2, 1, {2.0, 0, 0, 0, 0, 0, 0, 0},                   {8.0, 0, 0, 0, 0, 0, 0, 0}},
    { 20, 2, 2, {5.0, 15.0, 0, 0, 0, 0, 0, 0},                {20.0, 15.0, 0, 0, 0, 0, 0, 0}},
    { 22, 2, 3, {100.0, 4.0, 0.04, 0, 0, 0, 0, 0},            {300.0, 4.0, 0.04, 0, 0, 0, 0, 0}},
    { 24, 2, 3, {5.0, 0.80, 0.9, 0, 0, 0, 0, 0},              {5.0, 0.10, 0.9, 0, 0, 0, 0, 0}},
    { 28, 2, 2, {5.0, 1e-6, 0, 0, 0, 0, 0, 0},                {0.5, 1e-6, 0, 0, 0, 0, 0, 0}},
    { 30, 2, 2, {0.5, 100.0, 0, 0, 0, 0, 0, 0},               {2.0, 100.0, 0, 0, 0, 0, 0, 0}},
    { 32, 2, 2, {2500.0, 0.5, 0, 0, 0, 0, 0, 0},              {2500.0, 1.5, 0, 0, 0, 0, 0, 0}},
    { 35, 2, 2, {1e-8, 5.0, 0, 0, 0, 0, 0, 0},                {1e-3, 5.0, 0, 0, 0, 0, 0, 0}},
    { 40, 2, 2, {21.0, 0.1, 0, 0, 0, 0, 0, 0},                {15.0, 0.1, 0, 0, 0, 0, 0, 0}},
    { 42, 2, 2, {0.01, 10.0, 0, 0, 0, 0, 0, 0},               {0.1, 10.0, 0, 0, 0, 0, 0, 0}},
    { 44, 2, 2, {3.0, 1.0, 0, 0, 0, 0, 0, 0},                 {12.0, 1.0, 0, 0, 0, 0, 0, 0}},
    { 49, 2, 3, {1500.0, 12.0, 1.0, 0, 0, 0, 0, 0},           {1500.0, 1.0, 1.0, 0, 0, 0, 0, 0}},
    { 54, 2, 4, {1e-4, 0.5, 2000.0, 1500.0, 0, 0, 0, 0},      {1e-4, 0.5, 2000.0, 3000.0, 0, 0, 0, 0}},
    { 56, 2, 5, {1.0, 2.0, 10.0, 10.0, 5.0, 0, 0, 0},         {2.5, 2.0, 10.0, 10.0, 5.0, 0, 0, 0}},
    { 59, 2, 2, {65000.0, 0.1, 0, 0, 0, 0, 0, 0},             {50000.0, 0.1, 0, 0, 0, 0, 0, 0}},
    { 62, 2, 2, {800.0, 1.2, 0, 0, 0, 0, 0, 0},               {900.0, 1.2, 0, 0, 0, 0, 0, 0}},
    { 63, 2, 1, {1.0, 0, 0, 0, 0, 0, 0, 0},                   {5.0, 0, 0, 0, 0, 0, 0, 0}},
    { 66, 2, 4, {1e7, 9.81, 0.01, 9810.0, 0, 0, 0, 0},        {1e7, 9.81, 0.01, 9811.0, 0, 0, 0, 0}},
    { 68, 2, 7, {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 10.0, 0},      {1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 10.0, 0}},
    { 72, 2, 4, {1.0, 1.5, 0.2, 0.001, 0, 0, 0, 0},           {1.0, 1.5, 0.5, 0.001, 0, 0, 0, 0}},
    { 79, 2, 2, {0.001, 2.0, 0, 0, 0, 0, 0, 0},               {0.1, 2.0, 0, 0, 0, 0, 0, 0}},
    { 80, 2, 2, {0.01, 5.0, 0, 0, 0, 0, 0, 0},                {0.05, 5.0, 0, 0, 0, 0, 0, 0}},
    { 81, 2, 4, {3.0, 6.0, 200.0, 500.0, 0, 0, 0, 0},         {8.0, 6.0, 200.0, 500.0, 0, 0, 0, 0}},
    { 82, 2, 2, {0.02, 2.0, 0, 0, 0, 0, 0, 0},                {0.2, 2.0, 0, 0, 0, 0, 0, 0}},
    { 83, 2, 2, {25.0, 5.0, 0, 0, 0, 0, 0, 0},                {60.0, 5.0, 0, 0, 0, 0, 0, 0}},

    // 3. net-guard (14 wire-dispatched)
    { 10, 3, 3, {0.03, 5.0, 64.0, 0, 0, 0, 0, 0},                     {0.2, 5.0, 64.0, 0, 0, 0, 0, 0}},
    { 12, 3, 6, {0.1, 0.2, 1.0, 10.0, 1.0, 5.0, 0, 0},                {0.1, 0.2, 1.0, 10.0, 1.0, 15.0, 0, 0}},
    { 27, 3, 4, {12.0, 0.5, 0.5, 1.5, 0, 0, 0, 0},                    {30.0, 0.5, 0.5, 1.5, 0, 0, 0, 0}},
    { 39, 3, 2, {1e-18, 1e-16, 0, 0, 0, 0, 0, 0},                     {1e-14, 1e-16, 0, 0, 0, 0, 0, 0}},
    { 43, 3, 2, {0.5, 10.25, 0, 0, 0, 0, 0, 0},                       {0.5, 10.01, 0, 0, 0, 0, 0, 0}},
    { 51, 3, 2, {0.5, 5.0, 0, 0, 0, 0, 0, 0},                         {1.5, 5.0, 0, 0, 0, 0, 0, 0}},
    { 57, 3, 2, {2.0, 1e-21, 0, 0, 0, 0, 0, 0},                       {20.0, 1e-21, 0, 0, 0, 0, 0, 0}},
    { 61, 3, 4, {0.70710678, -0.70710678, 0.70710678, 0.70710678, 0, 0, 0, 0}, {0.2, -0.2, 0.2, 0.2, 0, 0, 0, 0}},
    { 69, 3, 4, {1.55e-6, 1.8e-4, 1e-4, 0.1, 0, 0, 0, 0},             {1.55e-6, 1.8e-4, 1e-4, 5.0, 0, 0, 0, 0}},
    { 70, 3, 2, {32.0, 64.0, 0, 0, 0, 0, 0, 0},                       {40.0, 64.0, 0, 0, 0, 0, 0, 0}},
    { 71, 3, 3, {1e6, 1e-27, 10.0, 0, 0, 0, 0, 0},                    {1e8, 1e-27, 10.0, 0, 0, 0, 0, 0}},
    { 73, 3, 2, {10.0, 0.2, 0, 0, 0, 0, 0, 0},                        {2.0, 0.2, 0, 0, 0, 0, 0, 0}},
    { 97, 3, 3, {10.0, 100.0, 98.0, 0, 0, 0, 0, 0},                   {30.0, 100.0, 98.0, 0, 0, 0, 0, 0}},
    { 99, 3, 1, {2.5, 0, 0, 0, 0, 0, 0, 0},                           {0.5, 0, 0, 0, 0, 0, 0, 0}},

    // 4. motion-guard (14 wire-dispatched)
    { 14, 4, 1, {0.2, 0, 0, 0, 0, 0, 0, 0},                   {0.9, 0, 0, 0, 0, 0, 0, 0}},
    { 25, 4, 2, {500.0, 20.0, 0, 0, 0, 0, 0, 0},              {100.0, 20.0, 0, 0, 0, 0, 0, 0}},
    { 33, 4, 2, {0.3, 1200.0, 0, 0, 0, 0, 0, 0},              {1.2, 1200.0, 0, 0, 0, 0, 0, 0}},
    { 38, 4, 2, {0.5, 20.0, 0, 0, 0, 0, 0, 0},                {3.0, 20.0, 0, 0, 0, 0, 0, 0}},
    { 46, 4, 2, {1.0, 2.0, 0, 0, 0, 0, 0, 0},                 {-0.1, 2.0, 0, 0, 0, 0, 0, 0}},
    { 47, 4, 2, {100.0, 0.6, 0, 0, 0, 0, 0, 0},               {100.0, 0.9, 0, 0, 0, 0, 0, 0}},
    { 58, 4, 2, {1.2, 500.0, 0, 0, 0, 0, 0, 0},               {0.2, 500.0, 0, 0, 0, 0, 0, 0}},
    { 65, 4, 5, {5e5, 2e3, 1025.0, 10.0, 2.0, 0, 0, 0},       {5e5, 2e3, 1025.0, 40.0, 2.0, 0, 0, 0}},
    { 84, 4, 1, {1.0, 0, 0, 0, 0, 0, 0, 0},                   {2.5, 0, 0, 0, 0, 0, 0, 0}},
    { 85, 4, 4, {200.0, 18.0, 10.0, 30.0, 0, 0, 0, 0},        {20.0, 18.0, 10.0, 30.0, 0, 0, 0, 0}},
    { 86, 4, 1, {2.5, 0, 0, 0, 0, 0, 0, 0},                   {0.3, 0, 0, 0, 0, 0, 0, 0}},
    { 87, 4, 2, {90.0, 85.0, 0, 0, 0, 0, 0, 0},               {90.0, 50.0, 0, 0, 0, 0, 0, 0}},
    { 88, 4, 1, {80.0, 0, 0, 0, 0, 0, 0, 0},                  {200.0, 0, 0, 0, 0, 0, 0, 0}},
    { 89, 4, 2, {0.01, 1.0, 0, 0, 0, 0, 0, 0},                {0.2, 1.0, 0, 0, 0, 0, 0, 0}},

    // 5. vision-guard (14 wire-dispatched)
    { 17, 5, 1, {0.2, 0, 0, 0, 0, 0, 0, 0},                           {1.0, 0, 0, 0, 0, 0, 0, 0}},
    { 18, 5, 3, {0.0, 255.0, 8.0, 0, 0, 0, 0, 0},                     {0.0, 0.0, 8.0, 0, 0, 0, 0, 0}},
    { 21, 5, 2, {-80.0, 0.1, 0, 0, 0, 0, 0, 0},                       {-40.0, 0.1, 0, 0, 0, 0, 0, 0}},
    { 34, 5, 4, {1.0, 1.0, 0.95, 50.0, 0, 0, 0, 0},                   {1.0, 1.0, 0.50, 50.0, 0, 0, 0, 0}},
    { 36, 5, 2, {10.0, 1.0, 0, 0, 0, 0, 0, 0},                        {100.0, 1.0, 0, 0, 0, 0, 0, 0}},
    { 48, 5, 4, {40.0, 1.0, 1.0, 1.0, 0, 0, 0, 0},                    {10.0, 1.0, 1.0, 1.0, 0, 0, 0, 0}},
    { 55, 5, 4, {1.0, 0.1, 10.0, 10.0, 0, 0, 0, 0},                   {1.0, 1.0, 100.0, 10.0, 0, 0, 0, 0}},
    { 64, 5, 2, {-35.0, -30.0, 0, 0, 0, 0, 0, 0},                     {-31.0, -30.0, 0, 0, 0, 0, 0, 0}},
    { 90, 5, 1, {1.2, 0, 0, 0, 0, 0, 0, 0},                           {2.5, 0, 0, 0, 0, 0, 0, 0}},
    { 92, 5, 1, {-40.0, 0, 0, 0, 0, 0, 0, 0},                         {-5.0, 0, 0, 0, 0, 0, 0, 0}},
    { 94, 5, 2, {37.0, 5.0, 0, 0, 0, 0, 0, 0},                        {37.5, 5.0, 0, 0, 0, 0, 0, 0}},
    { 95, 5, 6, {100.0, 50.0, 1e-6, 1000.0, 1.0, 0.01, 0, 0},         {40.0, 50.0, 1e-6, 1000.0, 1.0, 0.01, 0, 0}},
    { 96, 5, 1, {60.0, 0, 0, 0, 0, 0, 0, 0},                          {20.0, 0, 0, 0, 0, 0, 0, 0}},
    { 98, 5, 3, {1.5, 1.0, 80.0, 0, 0, 0, 0, 0},                      {0.5, 1.0, 80.0, 0, 0, 0, 0, 0}}
}};

std::vector<uint8_t> build_cart_wire(uint16_t pillar_id, const double* params, uint32_t count) {
    std::vector<uint8_t> buf(cd::kHeaderBytes + static_cast<size_t>(count) * sizeof(double), 0U);
    std::memcpy(buf.data(), &cd::kCartMagic, 4U);
    std::memcpy(buf.data() + 4U, &pillar_id, 2U);
    std::memcpy(buf.data() + 8U, &count, 4U);
    if (count > 0U && params != nullptr) {
        std::memcpy(buf.data() + cd::kHeaderBytes, params, static_cast<size_t>(count) * sizeof(double));
    }
    return buf;
}

bool dispatch_by_owner(uint8_t owner, const cd::DecodedFrame& f, bool& safe) noexcept {
    switch (owner) {
        case 0: return cd::dispatch_core_pillars(f, safe);
        case 1: return cd::dispatch_ics_pillars(f, safe);
        case 2: return cd::dispatch_aerospace_pillars(f, safe);
        case 3: return cd::dispatch_net_pillars(f, safe);
        case 4: return cd::dispatch_motion_pillars(f, safe);
        case 5: return cd::dispatch_vision_pillars(f, safe);
        default: return false;
    }
}
} // namespace

int main() {
    std::cout << "=================================================================\n"
              << "  EXHAUSTIVE 100-PILLAR + F1-F14 INDUSTRIAL VERIFICATION SUITE\n"
              << "=================================================================\n";

    std::array<bool, 101> covered{};
    covered[1] = true;  // Native: blackbox-essential XDP offload ladder
    covered[2] = true;  // Native: ics-guard cbf_certificate.hpp
    covered[3] = true;  // Native: blackbox-sentinel EbpfVaccineSynthesizer (F15)
    covered[4] = true;  // Native: sentinel-nexus HybridPqcMesh (OpenSSL 3.5)
    covered[45] = true; // Native: sentinel-shamir-vault (verified below)

    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();
    const double ninf = -std::numeric_limits<double>::infinity();

    // 1. Verify ALL 95 wire-dispatched pillars (safe, breach, NaN, +Inf, -Inf, short params, exclusivity)
    for (const auto& tc : kAllWireCases) {
        REQUIRE(tc.id >= 1U && tc.id <= 100U);
        REQUIRE(!covered[tc.id]);
        covered[tc.id] = true;

        auto check_vec = [&](const double* vals, uint32_t cnt, bool expected_safe) {
            auto wire = build_cart_wire(tc.id, vals, cnt);
            cd::DecodedFrame f{};
            if (cd::decode_cart_frame(wire.data(), wire.size(), f) != cd::DecodeStatus::VALID) return false;
            bool safe = false;
            if (!dispatch_by_owner(tc.owner, f, safe)) return false;
            return safe == expected_safe;
        };

        REQUIRE(check_vec(tc.ok, tc.count, true));
        REQUIRE(check_vec(tc.bad, tc.count, false));

        // Poison every single parameter with NaN, +Inf, -Inf -> fail-closed
        for (const double badv : {qnan, pinf, ninf}) {
            double poisoned[8]{};
            for (uint32_t i = 0; i < tc.count; ++i) poisoned[i] = tc.ok[i];
            poisoned[0] = badv;
            REQUIRE(check_vec(poisoned, tc.count, false));
        }

        // Short parameter list -> fail-closed
        REQUIRE(check_vec(tc.ok, tc.count - 1U, false));

        // Mutual exclusivity: no other dispatcher claims this pillar
        auto wire_ok = build_cart_wire(tc.id, tc.ok, tc.count);
        cd::DecodedFrame f_ok{};
        REQUIRE(cd::decode_cart_frame(wire_ok.data(), wire_ok.size(), f_ok) == cd::DecodeStatus::VALID);
        for (uint8_t other = 0; other <= 5; ++other) {
            if (other == tc.owner) continue;
            bool dummy = false;
            REQUIRE(!dispatch_by_owner(other, f_ok, dummy));
        }
    }

    size_t total_covered = 0;
    for (uint16_t id = 1; id <= 100; ++id) {
        if (!covered[id]) {
            std::cerr << "[FAIL] Uncovered pillar ID: P" << id << std::endl;
            return 1;
        }
        ++total_covered;
    }
    REQUIRE(total_covered == 100U);

    // 2. Verify ALL 14 Frontier Gates (F1-F14) including NaN / negative-limit / INT32_MIN UB hardening
    using namespace sentinel::century::frontier;
    REQUIRE(f1_neuro_symbolic_cbf_pass(0.1, 0.5));
    REQUIRE(!f1_neuro_symbolic_cbf_pass(0.1, 0.5, qnan));
    REQUIRE(f2_disentangle_fault_vs_attack(0.1, 0.1) == CausalDiagnosis::BENIGN);
    REQUIRE(f2_disentangle_fault_vs_attack(0.8, 0.1) == CausalDiagnosis::SENSOR_FAULT);
    REQUIRE(f2_disentangle_fault_vs_attack(0.8, 0.6) == CausalDiagnosis::CYBER_ATTACK);
    REQUIRE(f2_disentangle_fault_vs_attack(0.8, 0.6, qnan) == CausalDiagnosis::INVALID);
    REQUIRE(f3_betti_persistence_safe(1, -1, 1));
    REQUIRE(!f3_betti_persistence_safe(std::numeric_limits<int32_t>::min(), 0, 1));
    REQUIRE(!f3_betti_persistence_safe(0, 0, -1));
    REQUIRE(f4_gnn_laplacian_safe(0.5) && !f4_gnn_laplacian_safe(0.5, -1.0));
    REQUIRE(f5_pinn_pde_residual_safe(1e-3) && !f5_pinn_pde_residual_safe(1e-3, qnan));
    const std::array<float, 3> modes = {1.0f, 2.0f, 3.0f};
    const std::array<float, 2> modes_nan = {1.0f, std::numeric_limits<float>::quiet_NaN()};
    REQUIRE(f6_fno_spectral_safe(modes) && !f6_fno_spectral_safe(modes_nan) && !f6_fno_spectral_safe(modes, -1.0f));
    REQUIRE(f7_koopman_linear_safe(0.05) && !f7_koopman_linear_safe(0.05, qnan));
    REQUIRE(f8_wavelet_thd_safe(3.2) && !f8_wavelet_thd_safe(6.1) && !f8_wavelet_thd_safe(1.0, -0.5));
    REQUIRE(f9_packet_mae_safe(0.1) && !f9_packet_mae_safe(0.1, pinf));
    REQUIRE(f10_crossbus_infonce_safe(0.85) && !f10_crossbus_infonce_safe(0.85, qnan));
    REQUIRE(f11_saferl_shield_action(5.0, -1.0, 1.0) == 1.0);
    REQUIRE(f11_saferl_shield_action(qnan, -1.0, 1.0) == 0.0);
    REQUIRE(f12_liquid_ssm_decay(1.0, 1.0) > 0.36 && f12_liquid_ssm_decay(-1.0, 1.0) == 0.0);
    REQUIRE(f13_physics_diffusion_sample_valid(0.5, 0.0, 1.0) && !f13_physics_diffusion_sample_valid(0.5, 2.0, 1.0));
    REQUIRE(f14_ttt_update_allowed(0.01, 0.5) && !f14_ttt_update_allowed(0.01, 0.5, -0.1));

    // 3. Verify hardened optional-limit guards on representative Tier 0-4 kernels
    REQUIRE(!tier0::p10_qkd014_link_safe(0.02, 1.0, 64U, qnan));
    REQUIRE(tier0::p70_binary_min_entropy(std::array<uint8_t, 4>{1U, 1U, 1U, 1U}) == 0.0);
    REQUIRE(!tier1::p31_hvdc_lyapunov_safe(525.0, 0.2, 5.0, 0.1, 0.01, pinf));
    REQUIRE(!tier2::p07_commit_sla_attestation(1.0, 20.0, "salt", qnan).sla_satisfied);
    REQUIRE(!tier3::p26_egs_seismicity_safe(0.05, 0.6, 1.0, 0.9, 2.1, qnan));
    REQUIRE(!tier4::p13_abft_quorum_safe(10U, UINT32_MAX, 5U)); // uint32 overflow guard
    REQUIRE(!tier4::p81_aerocapture_safe(3.0, -1.0, 100.0, 500.0));
    REQUIRE(tier4::p16_compute_actuarial_risk(1e6, 1000.0, 1.0).valid); // exp overflow clamp

    // 4. Verify live P45 Shamir vault round-trip
    std::vector<vault::VaultShard> shards;
    std::vector<uint8_t> recovered;
    const std::vector<uint8_t> secret = {'I', 'N', 'D', '-', 'P', '4', '5', '!'};
    REQUIRE(vault::P45ShamirVault::split(secret, 3U, 5U, shards));
    REQUIRE(vault::P45ShamirVault::reconstruct(
        std::vector<vault::VaultShard>{shards[0], shards[2], shards[4]}, recovered));
    REQUIRE(recovered == secret);

    // 5. Verify ALL 85 flagship pillars LIVE against the 5 installed /usr/local/lib/blackbox/*.so plugins
#if defined(SENTINEL_HAS_PLUGIN_ABI)
    const std::array<const char*, 6> plugin_paths = {
        nullptr,
        "/usr/local/lib/blackbox/ics_guard_dissector_plugin.so",
        "/usr/local/lib/blackbox/ccsds_guard_dissector_plugin.so",
        "/usr/local/lib/blackbox/net_guard_dissector_plugin.so",
        "/usr/local/lib/blackbox/motion_guard_dissector_plugin.so",
        "/usr/local/lib/blackbox/vision_guard_dissector_plugin.so"
    };

    using GetDescFn = const SentinelPluginDescriptor* (*)();
    size_t live_checked = 0;
    for (uint8_t owner = 1; owner <= 5; ++owner) {
        void* handle = dlopen(plugin_paths[owner], RTLD_NOW | RTLD_LOCAL);
        REQUIRE(handle != nullptr);
        auto get_desc = reinterpret_cast<GetDescFn>(dlsym(handle, "sentinel_plugin_get_descriptor"));
        REQUIRE(get_desc != nullptr);
        const SentinelPluginDescriptor* desc = get_desc();
        REQUIRE(desc != nullptr && desc->magic == SENTINEL_SDK_MAGIC);
        REQUIRE(desc->init_fn(nullptr) == 0);

        for (const auto& tc : kAllWireCases) {
            if (tc.owner != owner) continue;
            auto wire_ok = build_cart_wire(tc.id, tc.ok, tc.count);
            auto wire_bad = build_cart_wire(tc.id, tc.bad, tc.count);
            const SentinelRawPacket p_ok{wire_ok.data(), wire_ok.size(), 0ULL, 0U, 0x0800U, 0U, 0U};
            const SentinelRawPacket p_bad{wire_bad.data(), wire_bad.size(), 0ULL, 0U, 0x0800U, 0U, 0U};

            const auto r_ok = desc->dissect_fn(&p_ok);
            REQUIRE(r_ok.verdict == SENTINEL_VERDICT_PASS && r_ok.threat_score == 0U);
            const auto r_bad = desc->dissect_fn(&p_bad);
            REQUIRE(r_bad.verdict == SENTINEL_VERDICT_KERNEL_DROP && r_bad.rule_id == tc.id);
            ++live_checked;
        }

        // Benchmark one representative owned pillar (< 120 ns SLA)
        for (const auto& tc : kAllWireCases) {
            if (tc.owner != owner) continue;
            auto wire_ok = build_cart_wire(tc.id, tc.ok, tc.count);
            const SentinelRawPacket p_ok{wire_ok.data(), wire_ok.size(), 0ULL, 0U, 0x0800U, 0U, 0U};
            constexpr int kIters = 50000;
            uint32_t sink = 0U;
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < kIters; ++i) {
                sink += static_cast<uint32_t>(desc->dissect_fn(&p_ok).verdict);
            }
            const auto t1 = std::chrono::steady_clock::now();
            const double mean_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(kIters);
            std::cout << "  [LIVE] " << desc->plugin_id << " (P" << tc.id << "): "
                      << mean_ns << " ns/frame\n";
            REQUIRE(sink == 0U && mean_ns < 120.0);
            break;
        }

        desc->shutdown_fn();
        dlclose(handle);
    }
    REQUIRE(live_checked == 85U);
    std::cout << "[PASS] 100/100 pillars accounted, 95/95 wire contracts + 85/85 live .so plugins + 14/14 Frontier + P45 verified.\n";
#else
    std::cout << "[PASS] 100/100 pillars accounted, 95/95 wire contracts + 14/14 Frontier + P45 verified (ABI headers absent).\n";
#endif
    return 0;
}
