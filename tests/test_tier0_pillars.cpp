#include "century/tier0_extreme_physics.hpp"
#include <array>
#include <cmath>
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
    using namespace sentinel::century::tier0;
    const double qnan = std::numeric_limits<double>::quiet_NaN();

    // P05
    REQUIRE(p05_ipc1000_compliant({true, 2, 2, 25.0, 32}) == true);
    REQUIRE(p05_ipc1000_compliant({false, 2, 2, 25.0, 32}) == false);
    // P08
    REQUIRE(p08_tempest_emsec_safe(7.9, 0.04) == true);
    REQUIRE(p08_tempest_emsec_safe(7.9, 0.42) == false);
    // P10
    REQUIRE(p10_qkd014_link_safe(0.03, 5.0, 64) == true);
    REQUIRE(p10_qkd014_link_safe(0.15, 5.0, 64) == false);
    // P12
    const auto snn = p12_lif_snn_step(0.5, 0.8, 1.0, 10.0, 1.0, 4.2);
    REQUIRE(snn.valid && snn.spike && snn.v_next == 0.0);
    REQUIRE(p12_lif_snn_step(0.5, 0.8, 1.0, 10.0, 1.0, 18.0).valid == false);
    // P18
    const std::array<uint64_t, 1> restricted = {0b11100100ULL};
    REQUIRE(p18_dna_synthesis_allowed(0b11100100ULL, restricted, 4, 2) == false);
    REQUIRE(p18_dna_synthesis_allowed(0b00011011ULL, restricted, 4, 2) == true);
    // P27
    REQUIRE(p27_qubit_pulse_safe(10.0, 0.6, 0.6, 1.57) == true);
    REQUIRE(p27_qubit_pulse_safe(40.0, 0.6, 0.6, 1.57) == false);
    // P34
    REQUIRE(p34_biometric_egate_pass(true, true, 0.94, 110.0) == true);
    REQUIRE(p34_biometric_egate_pass(true, false, 0.94, 110.0) == false);
    // P36 (Shannon k = log10(30) + log10(1.5) = 1.477 + 0.176 = 1.653 <= 1.85)
    REQUIRE(p36_bci_shannon_safe(30.0, 1.5) == true);
    REQUIRE(p36_bci_shannon_safe(100.0, 2.0) == false);
    // P39
    REQUIRE(p39_optical_clock_safe(1e-18, 2e-17) == true);
    REQUIRE(p39_optical_clock_safe(1e-12, 2e-17) == false);
    // P42
    REQUIRE(p42_quantum_nav_safe(0.01, 22.0) == true);
    REQUIRE(p42_quantum_nav_safe(0.01, 80.0) == false);
    // P51
    REQUIRE(p51_noble_tpc_safe(0.5, 5.0) == true);
    REQUIRE(p51_noble_tpc_safe(1.5, 5.0) == false);
    // P57
    REQUIRE(p57_gravwave_lock_safe(1.5, 1e-21) == true);
    REQUIRE(p57_gravwave_lock_safe(50.0, 1e-21) == false);
    // P61 (Ideal singlet CHSH S = 2*sqrt(2) ~= 2.828)
    const double inv_s2 = 1.0 / std::sqrt(2.0);
    REQUIRE(p61_bell_entanglement_valid(inv_s2, -inv_s2, inv_s2, inv_s2) == true);
    REQUIRE(p61_bell_entanglement_valid(0.5, 0.5, 0.5, 0.5) == false);
    // P66
    const double k_eff = 1.61e7, g = 9.81, t_int = 0.01;
    REQUIRE(p66_cold_atom_gravimeter_safe(k_eff, g, t_int, k_eff * g * t_int * t_int) == true);
    REQUIRE(p66_cold_atom_gravimeter_safe(k_eff, g, t_int, 0.0) == false);
    // P69
    REQUIRE(p69_pic_waveguide_safe(1.55e-6, 1.86e-4, 50e-6, 0.5) == true);
    REQUIRE(p69_pic_waveguide_safe(1.55e-6, 1.86e-4, 50e-6, 50.0) == false);
    // P70
    std::array<uint8_t, 64> bal_bits{};
    for (size_t i = 0; i < 64; ++i) bal_bits[i] = static_cast<uint8_t>(i & 1U);
    REQUIRE(p70_qrng_entropy_healthy(bal_bits) == true);
    bal_bits.fill(1);
    REQUIRE(p70_qrng_entropy_healthy(bal_bits) == false);
    // P71
    REQUIRE(p71_rydberg_rf_safe(1e6, 1e-27, 1.0) == true);
    REQUIRE(p71_rydberg_rf_safe(1e10, 1e-27, 1.0) == false);
    // P72
    REQUIRE(p72_thz_ndt_safe(1.0, 2.0, 1.0 / 3.0, 0.002) == true);
    REQUIRE(p72_thz_ndt_safe(1.0, 2.0, 0.80, 0.002) == false);
    // P73
    REQUIRE(p73_fso_turbulence_safe(12.0, 0.2) == true);
    REQUIRE(p73_fso_turbulence_safe(2.0, 0.9) == false);
    // P97
    REQUIRE(p97_dilution_fridge_safe(10.0, 100.0, 98.0) == true);
    REQUIRE(p97_dilution_fridge_safe(10.0, 100.0, 50.0) == false);
    REQUIRE(p97_dilution_fridge_safe(qnan, 100.0, 98.0) == false);

    std::cout << "[PASS] Tier 0: All 20/20 Extreme Physics, Quantum, Bio & Metrology Pillars verified.\n";
    return 0;
}