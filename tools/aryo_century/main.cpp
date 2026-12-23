#include "century/century.hpp"
#include "century/p45_shamir_vault.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <openssl/evp.h>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#if defined(SENTINEL_HAS_PLUGIN_ABI)
#include "sentinel/sdk/abi.hpp"
#include <dlfcn.h>
#endif

namespace {
using namespace sentinel::century;
namespace cd = sentinel::century::dispatch;

const char* priority_name(Priority p) noexcept {
    switch (p) {
        case Priority::P0: return "P0";
        case Priority::P1: return "P1";
        case Priority::P2: return "P2";
        case Priority::P3: return "P3";
    }
    return "??";
}

bool parse_priority(std::string_view sv, Priority& out) noexcept {
    if (sv == "P0" || sv == "p0") { out = Priority::P0; return true; }
    if (sv == "P1" || sv == "p1") { out = Priority::P1; return true; }
    if (sv == "P2" || sv == "p2") { out = Priority::P2; return true; }
    if (sv == "P3" || sv == "p3") { out = Priority::P3; return true; }
    return false;
}

std::string sha256_hex(const std::string& data) {
    unsigned char digest[EVP_MAX_MD_SIZE]{};
    unsigned int dlen = 0;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) return "";
    const bool ok =
        (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1) &&
        (EVP_DigestUpdate(ctx, data.data(), data.size()) == 1) &&
        (EVP_DigestFinal_ex(ctx, digest, &dlen) == 1);
    EVP_MD_CTX_free(ctx);
    if (!ok) return "";
    std::ostringstream hex;
    for (unsigned int i = 0; i < dlen; ++i) {
        hex << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(digest[i]);
    }
    return hex.str();
}

struct AuditCase {
    uint16_t id;
    uint8_t  owner; // 0=core, 1=ics, 2=ccsds, 3=net, 4=motion, 5=vision
    uint8_t  count;
    double   ok[8];
    double   bad[8];
};

const std::array<AuditCase, 95> kAuditCases = {{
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

bool verify_frontier_f1_f14() noexcept {
    using namespace sentinel::century::frontier;
    const std::array<float, 3> modes = {1.0f, 2.0f, 3.0f};
    return f1_neuro_symbolic_cbf_pass(0.1, 0.5) &&
           f2_disentangle_fault_vs_attack(0.8, 0.6) == CausalDiagnosis::CYBER_ATTACK &&
           f3_betti_persistence_safe(1, -1, 1) &&
           !f3_betti_persistence_safe(std::numeric_limits<int32_t>::min(), 0, 1) &&
           f4_gnn_laplacian_safe(0.5) &&
           f5_pinn_pde_residual_safe(1e-3) &&
           f6_fno_spectral_safe(modes) &&
           f7_koopman_linear_safe(0.05) &&
           f8_wavelet_thd_safe(3.2) &&
           f9_packet_mae_safe(0.1) &&
           f10_crossbus_infonce_safe(0.85) &&
           f11_saferl_shield_action(5.0, -1.0, 1.0) == 1.0 &&
           f12_liquid_ssm_decay(1.0, 1.0) > 0.36 &&
           f13_physics_diffusion_sample_valid(0.5, 0.0, 1.0) &&
           f14_ttt_update_allowed(0.01, 0.5);
}

bool verify_p45_vault() {
    std::vector<vault::VaultShard> shards;
    std::vector<uint8_t> out;
    const std::vector<uint8_t> sample = {'A', 'R', 'Y', 'O', '-', 'P', '4', '5'};
    return vault::P45ShamirVault::split(sample, 2U, 3U, shards) &&
           vault::P45ShamirVault::reconstruct(std::vector<vault::VaultShard>{shards[0], shards[2]}, out) &&
           (out == sample);
}

void print_help() {
    std::cout << R"(================================================================================
ARYO CENTURY: 100 GRAND STRATEGIC PILLARS & 15 FRONTIER CONTRACTS (Shared SDK)
================================================================================
Consolidated strictly into the 5 Flagship Cartridges (ics, aerospace, net,
motion, vision) + Core Platform Hosts (blackbox-essential/sentinel, nexus).

Usage:
  aryo century <action> [options]

Actions:
  list [--tier 0..4] [--priority P0..P3] [--host <name>]
  info <P01..P100>
  stats
  verify
  audit-all [plugin_dir]        Run all 95 wire pillars + F1-F14 + P45 + live JSON SHA-256 ledger
  bench-ics-p41 [plugin_path]   Benchmark P41 Synchrocheck inside ics_guard_dissector_plugin.so
  --plugin-desc
)" << std::endl;
}

int cmd_list(const std::vector<std::string>& args) {
    bool filter_tier = false, filter_prio = false, filter_host = false;
    uint8_t tier_val = 0;
    Priority prio_val = Priority::P0;
    std::string host_val;

    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--tier" && i + 1 < args.size()) {
            const std::string& v = args[++i];
            if (v.size() != 1 || v[0] < '0' || v[0] > '4') return 1;
            tier_val = static_cast<uint8_t>(v[0] - '0'); filter_tier = true;
        } else if (args[i] == "--priority" && i + 1 < args.size()) {
            if (!parse_priority(args[++i], prio_val)) return 1;
            filter_prio = true;
        } else if (args[i] == "--host" && i + 1 < args.size()) {
            host_val = args[++i]; filter_host = true;
        } else {
            std::cerr << "[-] Unknown option: " << args[i] << "\n";
            return 1;
        }
    }

    size_t shown = 0;
    for (const auto& p : kPillarRegistry) {
        if (filter_tier && p.tier != tier_val) continue;
        if (filter_prio && p.priority != prio_val) continue;
        if (filter_host && p.host_layer != host_val) continue;
        std::cout << p.code << "  | Tier " << static_cast<int>(p.tier)
                  << " | " << priority_name(p.priority)
                  << " | host=" << p.host_layer << "\n";
        ++shown;
    }
    std::cout << "[aryo-century] Displayed " << shown << " / " << kPillarRegistry.size() << " pillars.\n";
    return 0;
}

int cmd_info(const std::string& code) {
    for (const auto& p : kPillarRegistry) {
        if (p.code == code) {
            std::cout << "Pillar Code : " << p.code << "\n"
                      << "Numeric ID  : " << p.id << "\n"
                      << "Tier        : " << static_cast<int>(p.tier) << "\n"
                      << "Priority    : " << priority_name(p.priority) << "\n"
                      << "Owner       : " << p.host_layer << "\n";
            return 0;
        }
    }
    std::cerr << "[-] Pillar not found: " << code << "\n";
    return 1;
}

int cmd_stats() {
    std::array<size_t, 5> by_tier{};
    std::array<size_t, 4> by_prio{};
    for (const auto& p : kPillarRegistry) {
        by_tier[p.tier]++;
        by_prio[static_cast<size_t>(p.priority)]++;
    }
    std::cout << "========================================================\n"
              << "  SENTINEL CENTURY PILLARS — 5-CARTRIDGE OWNERSHIP MAP\n"
              << "========================================================\n"
              << "Total Pillars   : " << kPillarRegistry.size() << "\n"
              << "ics-guard       : " << count_pillars_for_host("ics-guard") << "\n"
              << "ccsds-guard     : " << count_pillars_for_host("ccsds-guard") << "\n"
              << "net-guard       : " << count_pillars_for_host("net-guard") << "\n"
              << "motion-guard    : " << count_pillars_for_host("motion-guard") << "\n"
              << "vision-guard    : " << count_pillars_for_host("vision-guard") << "\n"
              << "Core Platform   : "
              << (count_pillars_for_host("blackbox-essential") +
                  count_pillars_for_host("blackbox-sentinel") +
                  count_pillars_for_host("sentinel-nexus") +
                  count_pillars_for_host("sentinel-shamir-vault")) << "\n"
              << "By Tier         : T0=" << by_tier[0] << " T1=" << by_tier[1]
              << " T2=" << by_tier[2] << " T3=" << by_tier[3] << " T4=" << by_tier[4] << "\n"
              << "By Priority     : P0=" << by_prio[0] << " P1=" << by_prio[1]
              << " P2=" << by_prio[2] << " P3=" << by_prio[3] << "\n"
              << "Frontier Gates  : 15 (F1-F14 SDK + F15 in blackbox-sentinel)\n";
    return 0;
}

int cmd_verify() {
    size_t wire_pass = 0;
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    for (const auto& tc : kAuditCases) {
        auto w_ok = build_cart_wire(tc.id, tc.ok, tc.count);
        auto w_bad = build_cart_wire(tc.id, tc.bad, tc.count);
        double poisoned[8]{};
        for (uint32_t i = 0; i < tc.count; ++i) poisoned[i] = tc.ok[i];
        poisoned[0] = qnan;
        auto w_nan = build_cart_wire(tc.id, poisoned, tc.count);
        cd::DecodedFrame f_ok{}, f_bad{}, f_nan{};
        bool s_ok = false, s_bad = true, s_nan = true;
        const bool ok =
            (cd::decode_cart_frame(w_ok.data(), w_ok.size(), f_ok) == cd::DecodeStatus::VALID) &&
            (cd::decode_cart_frame(w_bad.data(), w_bad.size(), f_bad) == cd::DecodeStatus::VALID) &&
            (cd::decode_cart_frame(w_nan.data(), w_nan.size(), f_nan) == cd::DecodeStatus::VALID) &&
            dispatch_by_owner(tc.owner, f_ok, s_ok) && s_ok &&
            dispatch_by_owner(tc.owner, f_bad, s_bad) && !s_bad &&
            dispatch_by_owner(tc.owner, f_nan, s_nan) && !s_nan;
        if (ok) ++wire_pass;
    }

    const bool fr_ok = verify_frontier_f1_f14();
    const bool p45_ok = verify_p45_vault();
    std::cout << "[aryo-century] Wire Pillars (95) : " << wire_pass << " / 95 "
              << (wire_pass == 95U ? "PASS" : "FAIL") << "\n"
              << "[aryo-century] Frontier F1-F14   : " << (fr_ok ? "PASS" : "FAIL") << "\n"
              << "[aryo-century] P45Vault          : " << (p45_ok ? "PASS" : "FAIL") << "\n";
    return (wire_pass == 95U && fr_ok && p45_ok) ? 0 : 1;
}

int cmd_audit_all(const std::string& plugin_dir) {
    size_t core_pass = 0;
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    for (const auto& tc : kAuditCases) {
        if (tc.owner != 0) continue;
        auto w_ok = build_cart_wire(tc.id, tc.ok, tc.count);
        auto w_bad = build_cart_wire(tc.id, tc.bad, tc.count);
        double poisoned[8]{};
        for (uint32_t i = 0; i < tc.count; ++i) poisoned[i] = tc.ok[i];
        poisoned[0] = qnan;
        auto w_nan = build_cart_wire(tc.id, poisoned, tc.count);
        cd::DecodedFrame f_ok{}, f_bad{}, f_nan{};
        bool s_ok = false, s_bad = true, s_nan = true;
        if (cd::decode_cart_frame(w_ok.data(), w_ok.size(), f_ok) == cd::DecodeStatus::VALID &&
            cd::decode_cart_frame(w_bad.data(), w_bad.size(), f_bad) == cd::DecodeStatus::VALID &&
            cd::decode_cart_frame(w_nan.data(), w_nan.size(), f_nan) == cd::DecodeStatus::VALID &&
            cd::dispatch_core_pillars(f_ok, s_ok) && s_ok &&
            cd::dispatch_core_pillars(f_bad, s_bad) && !s_bad &&
            cd::dispatch_core_pillars(f_nan, s_nan) && !s_nan) {
            ++core_pass;
        }
    }

    const bool fr_ok = verify_frontier_f1_f14();
    const bool p45_ok = verify_p45_vault();

    std::array<size_t, 6> plugin_pass{};
    std::array<double, 6> plugin_ns{};
    const std::array<const char*, 6> so_names = {
        nullptr,
        "ics_guard_dissector_plugin.so",
        "ccsds_guard_dissector_plugin.so",
        "net_guard_dissector_plugin.so",
        "motion_guard_dissector_plugin.so",
        "vision_guard_dissector_plugin.so"
    };
    const std::array<const char*, 6> names = {
        "core", "ics-guard", "ccsds-guard", "net-guard", "motion-guard", "vision-guard"
    };

    size_t total_live_pass = 0;
#if defined(SENTINEL_HAS_PLUGIN_ABI)
    using GetDescFn = const SentinelPluginDescriptor* (*)();
    for (uint8_t owner = 1; owner <= 5; ++owner) {
        const std::string path = plugin_dir + "/" + so_names[owner];
        void* handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!handle) continue;
        auto get_desc = reinterpret_cast<GetDescFn>(dlsym(handle, "sentinel_plugin_get_descriptor"));
        const auto* desc = get_desc ? get_desc() : nullptr;
        if (!desc || desc->magic != SENTINEL_SDK_MAGIC || desc->init_fn(nullptr) != 0) {
            dlclose(handle);
            continue;
        }

        bool bench_done = false;
        for (const auto& tc : kAuditCases) {
            if (tc.owner != owner) continue;
            auto w_ok = build_cart_wire(tc.id, tc.ok, tc.count);
            auto w_bad = build_cart_wire(tc.id, tc.bad, tc.count);
            double poisoned[8]{};
            for (uint32_t i = 0; i < tc.count; ++i) poisoned[i] = tc.ok[i];
            poisoned[0] = qnan;
            auto w_nan = build_cart_wire(tc.id, poisoned, tc.count);
            const SentinelRawPacket p_ok{w_ok.data(), w_ok.size(), 0ULL, 0U, 0x0800U, 0U, 0U};
            const SentinelRawPacket p_bad{w_bad.data(), w_bad.size(), 0ULL, 0U, 0x0800U, 0U, 0U};
            const SentinelRawPacket p_nan{w_nan.data(), w_nan.size(), 0ULL, 0U, 0x0800U, 0U, 0U};
            if (desc->dissect_fn(&p_ok).verdict == SENTINEL_VERDICT_PASS &&
                desc->dissect_fn(&p_bad).verdict == SENTINEL_VERDICT_KERNEL_DROP &&
                desc->dissect_fn(&p_bad).rule_id == tc.id &&
                desc->dissect_fn(&p_nan).verdict == SENTINEL_VERDICT_KERNEL_DROP &&
                desc->dissect_fn(&p_nan).rule_id == tc.id) {
                ++plugin_pass[owner];
                ++total_live_pass;
            }
            if (!bench_done) {
                constexpr int kIters = 50000;
                uint32_t sink = 0U;
                const auto t0 = std::chrono::steady_clock::now();
                for (int i = 0; i < kIters; ++i) sink += static_cast<uint32_t>(desc->dissect_fn(&p_ok).verdict);
                const auto t1 = std::chrono::steady_clock::now();
                if (sink == 0U) {
                    plugin_ns[owner] = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(kIters);
                }
                bench_done = true;
            }
        }
        desc->shutdown_fn();
        dlclose(handle);
    }
#else
    (void)plugin_dir;
#endif

    const bool all_ok = (core_pass == 10U) && (total_live_pass == 85U) && fr_ok && p45_ok;
    std::ostringstream payload;
    payload << "{\n"
            << "  \"schema\": \"sentinel.century.industrial_audit.v1\",\n"
            << "  \"status\": \"" << (all_ok ? "PASS" : "FAIL") << "\",\n"
            << "  \"pillars_total\": 100,\n"
            << "  \"native_pillars\": [\"P01\", \"P02\", \"P03\", \"P04\", \"P45\"],\n"
            << "  \"core_wire_passed\": " << core_pass << ",\n"
            << "  \"core_wire_expected\": 10,\n"
            << "  \"flagship_live_passed\": " << total_live_pass << ",\n"
            << "  \"flagship_live_expected\": 85,\n"
            << "  \"frontier_f1_f14_pass\": " << (fr_ok ? "true" : "false") << ",\n"
            << "  \"p45_vault_pass\": " << (p45_ok ? "true" : "false") << ",\n"
            << "  \"cartridges\": {\n";
    for (uint8_t o = 1; o <= 5; ++o) {
        payload << "    \"" << names[o] << "\": { \"passed\": " << plugin_pass[o]
                << ", \"mean_ns\": " << std::fixed << std::setprecision(3) << plugin_ns[o] << " }"
                << (o < 5 ? "," : "") << "\n";
    }
    payload << "  },\n"
            << "  \"honest_gaps\": {\n"
            << "    \"missing_local_solvers\": [\"Z3\", \"dReal\", \"Lean 4\", \"zk-STARK prover\"],\n"
            << "    \"missing_local_hardware\": [\"BlueField-3/IPU\", \"TDX/SEV-SNP\", \"QKD-014\", \"physical plants\"]\n"
            << "  }";
    const std::string body = payload.str();
    const std::string digest = sha256_hex(body);
    std::cout << body << ",\n  \"sha256\": \"" << digest << "\"\n}\n";
    return all_ok ? 0 : 1;
}

int cmd_bench_ics_p41(const std::string& plugin_path) {
#if defined(SENTINEL_HAS_PLUGIN_ABI)
    void* handle = dlopen(plugin_path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle) { std::cerr << "[-] dlopen failed: " << plugin_path << "\n"; return 1; }
    using GetDescFn = const SentinelPluginDescriptor* (*)();
    auto get_desc = reinterpret_cast<GetDescFn>(dlsym(handle, "sentinel_plugin_get_descriptor"));
    if (!get_desc) { dlclose(handle); return 1; }
    const auto* desc = get_desc();
    if (!desc || desc->magic != SENTINEL_SDK_MAGIC || desc->init_fn(nullptr) != 0) { dlclose(handle); return 1; }
    const std::string pid = desc->plugin_id ? desc->plugin_id : "unknown";

    std::array<uint8_t, 36> frame{};
    const uint32_t magic = cd::kCartMagic, count = 3U;
    const uint16_t pillar_id = 41U;
    const double vals[3] = {2.0, 0.01, 1.0};
    std::memcpy(frame.data(), &magic, 4);
    std::memcpy(frame.data() + 4, &pillar_id, 2);
    std::memcpy(frame.data() + 8, &count, 4);
    std::memcpy(frame.data() + 12, vals, sizeof(vals));
    const SentinelRawPacket pkt{frame.data(), frame.size(), 0, 0, 0x0800, 0, 0};

    constexpr int kIters = 100000;
    uint32_t sink = 0U;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < kIters; ++i) sink += static_cast<uint32_t>(desc->dissect_fn(&pkt).verdict);
    const auto t1 = std::chrono::steady_clock::now();
    const double mean_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(kIters);

    desc->shutdown_fn(); dlclose(handle);
    std::cout << "[aryo-century] Cartridge: " << pid << "\n"
              << "[aryo-century] P41 Mean : " << mean_ns << " ns/frame (<120 ns SLA "
              << (mean_ns < 120.0 ? "PASS" : "FAIL") << ")\n";
    return (sink == 0U && mean_ns < 120.0) ? 0 : 1;
#else
    (void)plugin_path;
    return 1;
#endif
}
} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) { print_help(); return 0; }
    const std::string action = argv[1];
    if (action == "--plugin-desc") {
        std::cout << "[ext. century]          aryo century (list, info, stats, verify, audit-all, bench-ics-p41) [100 Pillars Mapped to 5 Flagship Cartridges]";
        return 0;
    }
    if (action == "-h" || action == "--help" || action == "help") { print_help(); return 0; }

    std::vector<std::string> rest;
    for (int i = 2; i < argc; ++i) rest.emplace_back(argv[i]);

    if (action == "list")  return cmd_list(rest);
    if (action == "stats") return cmd_stats();
    if (action == "verify") return cmd_verify();
    if (action == "audit-all") {
        return cmd_audit_all(rest.empty() ? "/usr/local/lib/blackbox" : rest[0]);
    }
    if (action == "info") {
        if (rest.empty()) { std::cerr << "[-] Usage: aryo century info <P01..P100>\n"; return 1; }
        return cmd_info(rest[0]);
    }
    if (action == "bench-ics-p41") {
        return cmd_bench_ics_p41(rest.empty() ? "/usr/local/lib/blackbox/ics_guard_dissector_plugin.so" : rest[0]);
    }
    std::cerr << "[-] Error: Unknown century action '" << action << "'. Run 'aryo century --help'.\n";
    return 1;
}
