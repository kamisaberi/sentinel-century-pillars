#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

namespace sentinel::century::tier0 {

// P05: Reference Hardware Specification "Blackbox Sentinel IPC-1000"
struct Ipc1000Profile {
    bool     has_tpm2{false};
    uint32_t ptp_nic_count{0};
    uint32_t dry_contact_relays{0};
    double   ambient_temp_c{25.0};
    uint32_t ram_gb{0};
};
[[nodiscard]] inline bool p05_ipc1000_compliant(const Ipc1000Profile& p) noexcept {
    return p.has_tpm2 && p.ptp_nic_count >= 2U && p.dry_contact_relays >= 1U &&
           std::isfinite(p.ambient_temp_c) && p.ambient_temp_c >= -40.0 && p.ambient_temp_c <= 85.0 &&
           p.ram_gb >= 16U;
}

// P08: EMSEC & TEMPEST Physical Side-Channel Sentry (SDIP-27 Level A)
[[nodiscard]] inline bool p08_tempest_emsec_safe(
    double rail_entropy_bits, double pmu_corr_coeff, double max_corr = 0.15) noexcept {
    return std::isfinite(rail_entropy_bits) && std::isfinite(pmu_corr_coeff) &&
           std::isfinite(max_corr) && max_corr >= 0.0 &&
           rail_entropy_bits >= 0.0 && std::abs(pmu_corr_coeff) <= max_corr;
}

// P10: Hardware Quantum Key Distribution Optical Interface (ETSI GS QKD 014)
// BB84 abort threshold QBER <= 0.11; OTP re-seed interval <= 10.0 s
[[nodiscard]] inline bool p10_qkd014_link_safe(
    double qber, double key_age_sec, uint32_t key_pool_bytes,
    double max_qber = 0.11, double max_key_age_sec = 10.0, uint32_t min_pool_bytes = 32U) noexcept {
    return std::isfinite(qber) && std::isfinite(key_age_sec) &&
           std::isfinite(max_qber) && std::isfinite(max_key_age_sec) &&
           max_qber >= 0.0 && max_key_age_sec >= 0.0 &&
           qber >= 0.0 && qber <= max_qber &&
           key_age_sec >= 0.0 && key_age_sec <= max_key_age_sec &&
           key_pool_bytes >= min_pool_bytes;
}

// P12: Neuromorphic Asynchronous DVS & Leaky Integrate-and-Fire (LIF) SNN Core
struct LifNeuronResult {
    bool   valid{false};
    bool   spike{false};
    double v_next{0.0};
};
[[nodiscard]] inline LifNeuronResult p12_lif_snn_step(
    double v_mem, double i_in, double dt_ms, double tau_ms, double v_th, double power_mw,
    double max_power_mw = 10.0) noexcept {
    LifNeuronResult r{};
    if (!std::isfinite(v_mem) || !std::isfinite(i_in) || !std::isfinite(dt_ms) ||
        !std::isfinite(tau_ms) || !std::isfinite(v_th) || !std::isfinite(power_mw) ||
        !std::isfinite(max_power_mw) || max_power_mw < 0.0 ||
        dt_ms <= 0.0 || tau_ms <= 0.0 || power_mw < 0.0 || power_mw > max_power_mw) {
        return r;
    }
    const double v = v_mem * std::exp(-dt_ms / tau_ms) + i_in;
    if (!std::isfinite(v)) return r;
    r.valid = true;
    if (v >= v_th) {
        r.spike = true;
        r.v_next = 0.0;
    } else {
        r.v_next = v;
    }
    return r;
}

// P18: Bio-Digital Synthesis & DNA k-mer Hamming Screening Sentry
[[nodiscard]] inline uint32_t p18_kmer_hamming_distance(uint64_t kmer_a, uint64_t kmer_b, uint32_t k_len) noexcept {
    const uint32_t len = std::min(k_len, 32U); // 2 bits per nucleotide
    uint32_t dist = 0;
    for (uint32_t i = 0; i < len; ++i) {
        const uint64_t ba = (kmer_a >> (2U * i)) & 0x3ULL;
        const uint64_t bb = (kmer_b >> (2U * i)) & 0x3ULL;
        if (ba != bb) ++dist;
    }
    return dist;
}
[[nodiscard]] inline bool p18_dna_synthesis_allowed(
    uint64_t candidate_kmer, std::span<const uint64_t> restricted_kmers, uint32_t k_len,
    uint32_t min_safe_hamming = 2U) noexcept {
    if (k_len == 0U || k_len > 32U) return false;
    for (uint64_t ref : restricted_kmers) {
        if (p18_kmer_hamming_distance(candidate_kmer, ref, k_len) < min_safe_hamming) {
            return false;
        }
    }
    return true;
}

// P27: Quantum Qubit Cryogenic Microwave Pulse Sentry (10 mK transmon AWG I/Q gate)
[[nodiscard]] inline bool p27_qubit_pulse_safe(
    double cryostat_mk, double awg_i, double awg_q, double rot_rad,
    double max_temp_mk = 25.0, double max_iq_amp = 1.0) noexcept {
    constexpr double kPi = 3.14159265358979323846;
    if (!std::isfinite(cryostat_mk) || !std::isfinite(awg_i) ||
        !std::isfinite(awg_q) || !std::isfinite(rot_rad) ||
        !std::isfinite(max_temp_mk) || !std::isfinite(max_iq_amp) ||
        max_temp_mk < 0.0 || max_iq_amp < 0.0) {
        return false;
    }
    const double iq = std::hypot(awg_i, awg_q);
    return std::isfinite(iq) &&
           cryostat_mk >= 0.0 && cryostat_mk <= max_temp_mk &&
           iq <= max_iq_amp && std::abs(rot_rad) <= kPi;
}

// P34: Sovereign Biometric Border E-Gate & Enclave Sentry (VIS1 zero-retention)
[[nodiscard]] inline bool p34_biometric_egate_pass(
    bool puf_ok, bool ram_only_ephemeral, double rppg_liveness, double latency_ms,
    double min_liveness = 0.85, double max_latency_ms = 150.0) noexcept {
    return puf_ok && ram_only_ephemeral &&
           std::isfinite(rppg_liveness) && std::isfinite(latency_ms) &&
           std::isfinite(min_liveness) && std::isfinite(max_latency_ms) &&
           min_liveness >= 0.0 && min_liveness <= 1.0 && max_latency_ms >= 0.0 &&
           rppg_liveness >= min_liveness && rppg_liveness <= 1.0 &&
           latency_ms >= 0.0 && latency_ms <= max_latency_ms;
}

// P36: Brain-Computer Interface & Neural Telemetry Sentry (Shannon limit k <= 1.85)
[[nodiscard]] inline bool p36_bci_shannon_safe(double charge_density_uc_cm2, double charge_per_phase_uc,
                                               double k_limit = 1.85) noexcept {
    if (!std::isfinite(charge_density_uc_cm2) || !std::isfinite(charge_per_phase_uc) ||
        !std::isfinite(k_limit) || charge_density_uc_cm2 <= 0.0 || charge_per_phase_uc <= 0.0) {
        return false;
    }
    const double k = std::log10(charge_density_uc_cm2) + std::log10(charge_per_phase_uc);
    return std::isfinite(k) && k <= k_limit;
}

// P39: Optical Atomic Clock & UTC Timekeeping Sentry (10^-18 comb Allan deviation)
[[nodiscard]] inline bool p39_optical_clock_safe(
    double allan_dev, double frac_freq_offset,
    double max_allan_dev = 1e-16, double max_offset = 1e-15) noexcept {
    return std::isfinite(allan_dev) && std::isfinite(frac_freq_offset) &&
           std::isfinite(max_allan_dev) && std::isfinite(max_offset) &&
           max_allan_dev >= 0.0 && max_offset >= 0.0 &&
           allan_dev >= 0.0 && allan_dev <= max_allan_dev &&
           std::abs(frac_freq_offset) <= max_offset;
}

// P42: Quantum Gravimetric Submarine Navigation Guard (div/curl consistency & drift)
[[nodiscard]] inline bool p42_quantum_nav_safe(
    double b_curl_norm_nt_m, double drift_m_per_1000h,
    double max_curl_nt_m = 0.05, double max_drift_m = 50.0) noexcept {
    return std::isfinite(b_curl_norm_nt_m) && std::isfinite(drift_m_per_1000h) &&
           std::isfinite(max_curl_nt_m) && std::isfinite(max_drift_m) &&
           max_curl_nt_m >= 0.0 && max_drift_m >= 0.0 &&
           b_curl_norm_nt_m >= 0.0 && b_curl_norm_nt_m <= max_curl_nt_m &&
           drift_m_per_1000h >= 0.0 && drift_m_per_1000h <= max_drift_m;
}

// P51: Cryogenic Noble Liquid Neutrino & Dark-Matter TPC Sentry (100 kV Paschen crowbar)
[[nodiscard]] inline bool p51_noble_tpc_safe(
    double drift_kv_cm, double electron_lifetime_ms,
    double max_field_kv_cm = 1.0, double min_lifetime_ms = 2.0) noexcept {
    return std::isfinite(drift_kv_cm) && std::isfinite(electron_lifetime_ms) &&
           std::isfinite(max_field_kv_cm) && std::isfinite(min_lifetime_ms) &&
           max_field_kv_cm >= 0.0 && min_lifetime_ms >= 0.0 &&
           drift_kv_cm >= 0.0 && drift_kv_cm <= max_field_kv_cm &&
           electron_lifetime_ms >= min_lifetime_ms;
}

// P57: Gravitational-Wave Laser Interferometer Seismic Sentry (h ~ 10^-21 cavity lock)
[[nodiscard]] inline bool p57_gravwave_lock_safe(
    double seismic_rms_nm, double strain_h,
    double max_seismic_nm = 10.0, double max_strain_h = 1e-19) noexcept {
    return std::isfinite(seismic_rms_nm) && std::isfinite(strain_h) &&
           std::isfinite(max_seismic_nm) && std::isfinite(max_strain_h) &&
           max_seismic_nm >= 0.0 && max_strain_h >= 0.0 &&
           seismic_rms_nm >= 0.0 && seismic_rms_nm <= max_seismic_nm &&
           std::abs(strain_h) <= max_strain_h;
}

// P61: Orbital Quantum Entanglement & CHSH Bell-Test Sentry (2.0 < S <= 2*sqrt(2)+eps)
[[nodiscard]] inline double p61_compute_chsh_s(double e00, double e01, double e10, double e11) noexcept {
    return std::abs(e00 - e01 + e10 + e11);
}
[[nodiscard]] inline bool p61_bell_entanglement_valid(double e00, double e01, double e10, double e11) noexcept {
    if (!std::isfinite(e00) || !std::isfinite(e01) || !std::isfinite(e10) || !std::isfinite(e11)) {
        return false;
    }
    const double s = p61_compute_chsh_s(e00, e01, e10, e11);
    const double tsirelson_max = 2.0 * std::sqrt(2.0) + 0.05;
    return std::isfinite(s) && (s > 2.0) && (s <= tsirelson_max);
}

// P66: Cold-Atom Quantum Inertial Gravimeter Fringe Sentry (delta_phi = k_eff * g * T^2)
[[nodiscard]] inline bool p66_cold_atom_gravimeter_safe(
    double k_eff_rad_m, double g_mps2, double t_interrogate_s, double measured_phase_rad,
    double max_phase_err_rad = 1e-3) noexcept {
    if (!std::isfinite(k_eff_rad_m) || !std::isfinite(g_mps2) ||
        !std::isfinite(t_interrogate_s) || !std::isfinite(measured_phase_rad) ||
        !std::isfinite(max_phase_err_rad) || max_phase_err_rad < 0.0 ||
        k_eff_rad_m <= 0.0 || t_interrogate_s <= 0.0) {
        return false;
    }
    const double expected = k_eff_rad_m * g_mps2 * t_interrogate_s * t_interrogate_s;
    return std::isfinite(expected) && std::abs(measured_phase_rad - expected) <= max_phase_err_rad;
}

// P69: Photonic Integrated Circuit (PIC) Waveguide Thermal Phase CBF
[[nodiscard]] inline bool p69_pic_waveguide_safe(
    double wavelength_m, double dn_dt, double length_m, double delta_t_k,
    double max_phase_shift_rad = 0.063) noexcept {
    constexpr double kTwoPi = 6.28318530717958647692;
    if (!std::isfinite(wavelength_m) || wavelength_m <= 0.0 || !std::isfinite(dn_dt) ||
        !std::isfinite(length_m) || length_m <= 0.0 || !std::isfinite(delta_t_k) ||
        !std::isfinite(max_phase_shift_rad) || max_phase_shift_rad < 0.0) {
        return false;
    }
    const double delta_phi = (kTwoPi / wavelength_m) * dn_dt * length_m * delta_t_k;
    return std::isfinite(delta_phi) && std::abs(delta_phi) <= max_phase_shift_rad;
}

// P70: Optical QRNG Vacuum Fluctuation Entropy Guard (NIST SP 800-90B MCV binary min-entropy)
[[nodiscard]] inline double p70_binary_min_entropy(std::span<const uint8_t> bits) noexcept {
    if (bits.empty()) return 0.0;
    size_t ones = 0;
    size_t zeros = 0;
    for (uint8_t b : bits) {
        if (b == 1U) ++ones;
        else if (b == 0U) ++zeros;
        else return 0.0;
    }
    const size_t total = ones + zeros;
    const size_t m = std::max(ones, zeros);
    if (m == total) return 0.0; // Avoid negative zero from -log2(1.0)
    const double p_max = static_cast<double>(m) / static_cast<double>(total);
    return -std::log2(p_max);
}
[[nodiscard]] inline bool p70_qrng_entropy_healthy(
    std::span<const uint8_t> bits, double min_h_inf = 0.999) noexcept {
    return std::isfinite(min_h_inf) && min_h_inf >= 0.0 && min_h_inf <= 1.0 &&
           p70_binary_min_entropy(bits) >= min_h_inf;
}

// P71: Cold-Atom Rydberg RF Quantum Electric Field Sentry (E = h * df / dipole_mu)
[[nodiscard]] inline bool p71_rydberg_rf_safe(
    double splitting_hz, double dipole_moment_cm, double max_e_field_v_m) noexcept {
    constexpr double kPlanck = 6.62607015e-34;
    if (!std::isfinite(splitting_hz) || splitting_hz < 0.0 ||
        !std::isfinite(dipole_moment_cm) || dipole_moment_cm <= 0.0 ||
        !std::isfinite(max_e_field_v_m) || max_e_field_v_m <= 0.0) {
        return false;
    }
    const double e_field = (kPlanck * splitting_hz) / dipole_moment_cm;
    return std::isfinite(e_field) && e_field <= max_e_field_v_m;
}

// P72: Terahertz Non-Destructive Aerospace Skin Sentry (Fresnel reflection + KK residual)
[[nodiscard]] inline bool p72_thz_ndt_safe(
    double n1, double n2, double measured_refl_abs, double kk_residual,
    double max_refl_err = 0.02, double max_kk_err = 0.01) noexcept {
    if (!std::isfinite(n1) || !std::isfinite(n2) || n1 < 0.0 || n2 < 0.0 || (n1 + n2) <= 0.0 ||
        !std::isfinite(measured_refl_abs) || !std::isfinite(kk_residual) ||
        !std::isfinite(max_refl_err) || !std::isfinite(max_kk_err) ||
        max_refl_err < 0.0 || max_kk_err < 0.0) {
        return false;
    }
    const double expected_r = std::abs((n1 - n2) / (n1 + n2));
    return std::isfinite(expected_r) &&
           std::abs(measured_refl_abs - expected_r) <= max_refl_err &&
           std::abs(kk_residual) <= max_kk_err;
}

// P73: Free-Space Optical (FSO) Atmospheric Turbulence Sentry (Fried r_0 & scintillation)
[[nodiscard]] inline bool p73_fso_turbulence_safe(
    double fried_r0_cm, double scintillation_idx,
    double min_r0_cm = 5.0, double max_scint = 0.5) noexcept {
    return std::isfinite(fried_r0_cm) && std::isfinite(scintillation_idx) &&
           std::isfinite(min_r0_cm) && std::isfinite(max_scint) &&
           min_r0_cm >= 0.0 && max_scint >= 0.0 &&
           fried_r0_cm >= min_r0_cm && scintillation_idx >= 0.0 && scintillation_idx <= max_scint;
}

// P97: Dilution Refrigerator Multi-Stage Helium Capillary Sentry (10 mK mass-balance)
[[nodiscard]] inline bool p97_dilution_fridge_safe(
    double mixing_chamber_mk, double m_dot_in_umol_s, double m_dot_out_umol_s,
    double max_temp_mk = 20.0, double max_imbalance_umol_s = 15.0) noexcept {
    if (!std::isfinite(mixing_chamber_mk) || !std::isfinite(m_dot_in_umol_s) ||
        !std::isfinite(m_dot_out_umol_s) || !std::isfinite(max_temp_mk) ||
        !std::isfinite(max_imbalance_umol_s) || max_temp_mk < 0.0 || max_imbalance_umol_s < 0.0) {
        return false;
    }
    const double imbalance = std::abs(m_dot_in_umol_s - m_dot_out_umol_s);
    return std::isfinite(imbalance) &&
           mixing_chamber_mk >= 0.0 && mixing_chamber_mk <= max_temp_mk &&
           imbalance <= max_imbalance_umol_s;
}

} // namespace sentinel::century::tier0
