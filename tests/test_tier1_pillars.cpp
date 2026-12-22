#include "century/tier1_kernel_propulsion.hpp"
#include <array>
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
    using namespace sentinel::century::tier1;
    const double qnan = std::numeric_limits<double>::quiet_NaN();

    // P11
    REQUIRE(p11_ebpf_livepatch_safe(1, 2, 0.8, 0) == true);
    REQUIRE(p11_ebpf_livepatch_safe(2, 2, 0.8, 0) == false);
    REQUIRE(p11_ebpf_livepatch_safe(1, 2, 0.8, 1) == false);
    // P22
    REQUIRE(p22_dew_optic_safe(100.0, 5.0, 0.04) == true);
    REQUIRE(p22_dew_optic_safe(300.0, 2.0, 0.04) == false);
    // P24 (Kantrowitz at Mach 5.0 ~= 0.648)
    const double k5 = p24_kantrowitz_min_area_ratio(5.0);
    REQUIRE(k5 > 0.60 && k5 < 0.70);
    REQUIRE(p24_scramjet_unstart_safe(5.0, 0.80, 0.9) == true);
    REQUIRE(p24_scramjet_unstart_safe(5.0, 0.40, 0.9) == false);
    // P31
    REQUIRE(p31_hvdc_lyapunov_safe(525.0, 0.2, 5.0, 0.1, 0.01) == true);
    REQUIRE(p31_hvdc_lyapunov_safe(900.0, 0.2, 5.0, 0.1, 0.01) == false);
    // P43
    REQUIRE(p43_synchrotron_beam_safe(0.2, 64.28) == true);
    REQUIRE(p43_synchrotron_beam_safe(0.2, 64.01) == false);
    // P53
    REQUIRE(p53_uhv_gis_safe(1.5, 4.0, 8.9) == true);
    REQUIRE(p53_uhv_gis_safe(1.5, 9.5, 8.9) == false);
    // P54
    REQUIRE(p54_tps_safe(1e-4, 0.5, 5000.0, 2100.0) == true);
    REQUIRE(p54_tps_safe(1e-2, 0.1, 7000.0, 2900.0) == false);
    // P56
    REQUIRE(p56_cryo_aviation_safe(1.5, 3.0, 10.0, 10.5, 5.0) == true);
    REQUIRE(p56_cryo_aviation_safe(1.5, 3.0, 25.0, 10.0, 5.0) == false);
    // P60
    REQUIRE(p60_sco2_brayton_safe(2.5, 3.2, 28000.0) == true);
    REQUIRE(p60_sco2_brayton_safe(3.0, 3.2, 28000.0) == false);
    // P65
    REQUIRE(p65_submarine_quieting_safe(500000.0, 2300.0, 1025.0, 10.0, 1.5) == true);
    REQUIRE(p65_submarine_quieting_safe(100000.0, 2300.0, 1025.0, 25.0, 1.5) == false);
    // P67
    REQUIRE(p67_smes_quench_safe(12.0) == true);
    REQUIRE(p67_smes_quench_safe(150.0) == false);
    // P68
    REQUIRE(p68_dircm_nfz_safe({1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, 15.0) == true);
    REQUIRE(p68_dircm_nfz_safe({1.0, 0.0, 0.0}, {0.99, 0.05, 0.0}, 15.0) == false);
    // P75
    REQUIRE(p75_spallation_target_safe(4.5, 0.5) == true);
    REQUIRE(p75_spallation_target_safe(5.5, 0.5) == false);
    // P76
    REQUIRE(p76_icf_symmetry_safe(1.996, 2.004, 2.000) == true);
    REQUIRE(p76_icf_symmetry_safe(1.90, 2.10, 2.00) == false);
    // P77
    REQUIRE(p77_srf_cavity_safe(30.0, 1.0) == true);
    REQUIRE(p77_srf_cavity_safe(30.0, 2.5) == false);
    // P89
    REQUIRE(p89_maglev_dq_phase_safe(0.02, 1.0) == true);
    REQUIRE(p89_maglev_dq_phase_safe(0.20, 1.0) == false);
    // P98
    REQUIRE(p98_exascale_cooling_safe(1.8, 1.2, 95.0) == true);
    REQUIRE(p98_exascale_cooling_safe(0.8, 1.2, 95.0) == false);
    // P99
    REQUIRE(p99_wakefield_safe(3.2) == true);
    REQUIRE(p99_wakefield_safe(0.5) == false);
    REQUIRE(p99_wakefield_safe(qnan) == false);

    std::cout << "[PASS] Tier 1: All 18/18 remaining Kernel, Propulsion & Accelerator Pillars verified (20/20 total with P01 & P03).\n";
    return 0;
}