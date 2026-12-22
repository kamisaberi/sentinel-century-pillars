#include "century/tier2_trust_transit_fab.hpp"
#include <array>
#include <cstdint>
#include <iostream>
#include <limits>

#define REQUIRE(cond)                                                              \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::cerr << "[FAIL] Line " << __LINE__ << ": " #cond << std::endl;   \
            return 1;                                                              \
        }                                                                          \
    } while (0)

int main() {
    using namespace sentinel::century::tier2;
    const double qnan = std::numeric_limits<double>::quiet_NaN();

    // P06
    REQUIRE(p06_enclave_attested(true, true, true) == true);
    REQUIRE(p06_enclave_attested(true, true, false) == false);
    std::array<uint8_t, 16> sec{};
    sec.fill(0x5A);
    p06_zeroize_enclave_buffer(sec);
    for (uint8_t b : sec) REQUIRE(b == 0U);

    // P07
    const auto zk_ok = p07_commit_sla_attestation(1.5, 42.0, "deadbeef");
    const auto zk_bad = p07_commit_sla_attestation(-0.1, 42.0, "deadbeef");
    REQUIRE(zk_ok.sla_satisfied == true && zk_ok.commitment_hex.size() == 64);
    REQUIRE(zk_bad.sla_satisfied == false && zk_bad.commitment_hex != zk_ok.commitment_hex);

    // P25
    REQUIRE(p25_etcs_headway_safe(500.0, 20.0) == true);
    REQUIRE(p25_etcs_headway_safe(100.0, 20.0) == false);

    // P38
    REQUIRE(p38_crane_sway_safe(1.1, 25.0) == true);
    REQUIRE(p38_crane_sway_safe(2.8, 25.0) == false);

    // P45: Shamir (3,5) secret sharing round-trip over GF(2^8) from ANY 3 shares
    std::array<uint8_t, ShamirGf256::MAX_SHARES> sx{}, sy{};
    REQUIRE(ShamirGf256::split_byte(0xC7U, 3, 5, 0x123456789ABCDEF0ULL, sx, sy) == true);
    const std::array<uint8_t, 3> sub_x1 = {sx[0], sx[2], sx[4]};
    const std::array<uint8_t, 3> sub_y1 = {sy[0], sy[2], sy[4]};
    uint8_t rec1 = 0;
    REQUIRE(ShamirGf256::reconstruct_byte(sub_x1, sub_y1, rec1) == true);
    REQUIRE(rec1 == 0xC7U);
    const std::array<uint8_t, 3> sub_x2 = {sx[1], sx[3], sx[4]};
    const std::array<uint8_t, 3> sub_y2 = {sy[1], sy[3], sy[4]};
    uint8_t rec2 = 0;
    REQUIRE(ShamirGf256::reconstruct_byte(sub_x2, sub_y2, rec2) == true);
    REQUIRE(rec2 == 0xC7U);

    // P47, P58, P84, P85, P86, P87, P95, P96, P100
    REQUIRE(p47_hyperloop_safe(100.0, 0.55) == true);
    REQUIRE(p47_hyperloop_safe(100.0, 0.85) == false);
    REQUIRE(p58_icebreaker_safe(1.8, 450.0) == true);
    REQUIRE(p58_icebreaker_safe(0.2, 450.0) == false);
    REQUIRE(p84_hydrofoil_safe(1.1) == true);
    REQUIRE(p84_hydrofoil_safe(2.5) == false);
    REQUIRE(p85_tbm_rankine_safe(200.0, 18.0, 12.0, 30.0) == true);
    REQUIRE(p85_tbm_rankine_safe(10.0, 18.0, 12.0, 30.0) == false);
    REQUIRE(p86_straddle_carrier_safe(2.5) == true);
    REQUIRE(p86_straddle_carrier_safe(0.3) == false);
    REQUIRE(p87_ecp_brake_safe(88.0, 84.0) == true);
    REQUIRE(p87_ecp_brake_safe(90.0, 70.0) == false);
    REQUIRE(p95_cmp_safe(12.0, 5.0, 1e-13, 2e4, 1.5, 1e-8) == true);
    REQUIRE(p95_cmp_safe(2.0, 5.0, 1e-13, 2e4, 1.5, 1e-8) == false);
    REQUIRE(p96_ald_nonoverlap_safe(65.0) == true);
    REQUIRE(p96_ald_nonoverlap_safe(20.0) == false);
    REQUIRE(p100_constitutional_guard_pass(true, true, true) == true);
    REQUIRE(p100_constitutional_guard_pass(true, false, true) == false);
    REQUIRE(p96_ald_nonoverlap_safe(qnan) == false);

    std::cout << "[PASS] Tier 2: All 14/14 remaining Trust, Transit & Fab Pillars verified (15/15 total with P04).\n";
    return 0;
}