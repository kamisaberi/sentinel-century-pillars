#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace sentinel::century::tier1 {

// P11: Sub-Millisecond Zero-Reboot eBPF Live-Patching (freplace / RCU < 2 ms, 0 drops)
[[nodiscard]] inline bool p11_ebpf_livepatch_safe(
    uint32_t old_gen, uint32_t new_gen, double swap_latency_ms, uint64_t dropped_packets,
    double max_swap_ms = 2.0) noexcept {
    return (new_gen > old_gen) && std::isfinite(swap_latency_ms) &&
           swap_latency_ms >= 0.0 && swap_latency_ms <= max_swap_ms &&
           dropped_packets == 0ULL;
}

// P22: High-Energy Laser Directed Energy Weapon (DEW) Optic Guard (50-300 kW)
[[nodiscard]] inline bool p22_dew_optic_safe(
    double power_kw, double spot_area_cm2, double wfe_rms_waves,
    double max_intensity_kw_cm2 = 50.0, double max_wfe_waves = 0.07) noexcept {
    if (!std::isfinite(power_kw) || !std::isfinite(spot_area_cm2) || !std::isfinite(wfe_rms_waves) ||
        power_kw < 0.0 || spot_area_cm2 <= 0.0 || wfe_rms_waves < 0.0) {
        return false;
    }
    return (power_kw / spot_area_cm2) <= max_intensity_kw_cm2 && wfe_rms_waves <= max_wfe_waves;
}

// P24: Hypersonic Scramjet Shock-Train Unstart Guard (Exact Kantrowitz Contraction Limit)
[[nodiscard]] inline double p24_kantrowitz_min_area_ratio(double mach, double gamma = 1.4) noexcept {
    if (!std::isfinite(mach) || !std::isfinite(gamma) || mach <= 1.0 || gamma <= 1.0) {
        return 1.0;
    }
    const double g = gamma;
    const double m2 = mach * mach;
    const double m_after_sq = (1.0 + 0.5 * (g - 1.0) * m2) / (g * m2 - 0.5 * (g - 1.0));
    if (m_after_sq <= 0.0) return 1.0;
    const double m_after = std::sqrt(m_after_sq);
    const double exp_a = (g + 1.0) / (2.0 * (g - 1.0));
    const double a_star_ratio = (1.0 / m_after) * std::pow((2.0 / (g + 1.0)) * (1.0 + 0.5 * (g - 1.0) * m_after_sq), exp_a);
    return 1.0 / a_star_ratio; // Minimum A_throat / A_capture to self-start
}
[[nodiscard]] inline bool p24_scramjet_unstart_safe(
    double mach, double area_ratio_t_c, double eq_ratio, double max_eq_ratio = 1.2) noexcept {
    if (!std::isfinite(mach) || !std::isfinite(area_ratio_t_c) || !std::isfinite(eq_ratio)) return false;
    return mach >= 1.5 && area_ratio_t_c >= p24_kantrowitz_min_area_ratio(mach) &&
           eq_ratio >= 0.0 && eq_ratio <= max_eq_ratio;
}

// P31: HVDC Interconnector & MMC/VSC Valve Commutation Sentry (Lyapunov Energy Margin)
[[nodiscard]] inline bool p31_hvdc_lyapunov_safe(
    double v_dc_kv, double delta_i_ka, double delta_v_kv, double l_h, double c_f,
    double max_v_kv = 800.0, double max_energy_mj = 15.0) noexcept {
    if (!std::isfinite(v_dc_kv) || !std::isfinite(delta_i_ka) || !std::isfinite(delta_v_kv) ||
        !std::isfinite(l_h) || !std::isfinite(c_f) || l_h < 0.0 || c_f < 0.0) {
        return false;
    }
    const double v_energy_mj = 0.5 * l_h * (delta_i_ka * delta_i_ka) + 0.5 * c_f * (delta_v_kv * delta_v_kv);
    return std::abs(v_dc_kv) <= max_v_kv && v_energy_mj <= max_energy_mj;
}

// P43: Superconducting Synchrotron 350 MJ Beam Dump Sentry
[[nodiscard]] inline bool p43_synchrotron_beam_safe(
    double blm_loss_w_m, double betatron_tune, double max_loss_w_m = 1.0, double min_tune_margin = 0.05) noexcept {
    if (!std::isfinite(blm_loss_w_m) || !std::isfinite(betatron_tune) || blm_loss_w_m < 0.0) return false;
    const double frac = betatron_tune - std::floor(betatron_tune);
    const double d_int = std::min(frac, 1.0 - frac);
    const double d_half = std::abs(frac - 0.5);
    return blm_loss_w_m <= max_loss_w_m && std::min(d_int, d_half) >= min_tune_margin;
}

// P53: UHV Gas-Insulated Switchgear (GIS) Dielectric Sentry (800-1200 kV Paschen & PD)
[[nodiscard]] inline bool p53_uhv_gis_safe(
    double pd_pc, double e_field_kv_mm, double paschen_breakdown_kv_mm,
    double max_pd_pc = 5.0) noexcept {
    return std::isfinite(pd_pc) && std::isfinite(e_field_kv_mm) && std::isfinite(paschen_breakdown_kv_mm) &&
           pd_pc >= 0.0 && pd_pc <= max_pd_pc &&
           e_field_kv_mm >= 0.0 && e_field_kv_mm < paschen_breakdown_kv_mm;
}

// P54: Hypersonic Aerothermal TPS Stagnation Sentry (Sutton-Graves / Fay-Riddell scaling)
[[nodiscard]] inline double p54_sutton_graves_heat_flux_w_m2(
    double rho_kg_m3, double nose_radius_m, double velocity_mps) noexcept {
    constexpr double kSG = 1.7415e-4; // Earth air SI constant
    if (!std::isfinite(rho_kg_m3) || !std::isfinite(nose_radius_m) || !std::isfinite(velocity_mps) ||
        rho_kg_m3 < 0.0 || nose_radius_m <= 0.0 || velocity_mps < 0.0) {
        return 1e30;
    }
    return kSG * std::sqrt(rho_kg_m3 / nose_radius_m) * velocity_mps * velocity_mps * velocity_mps;
}
[[nodiscard]] inline bool p54_tps_safe(
    double rho_kg_m3, double nose_radius_m, double velocity_mps, double wall_temp_k,
    double max_flux_w_m2 = 5e7, double max_temp_k = 2800.0) noexcept {
    return std::isfinite(wall_temp_k) && wall_temp_k >= 0.0 && wall_temp_k < max_temp_k &&
           p54_sutton_graves_heat_flux_w_m2(rho_kg_m3, nose_radius_m, velocity_mps) <= max_flux_w_m2;
}

// P56: Megawatt Cryogenic Electric Aviation Propulsion Sentry (Paschen + yaw asymmetry)
[[nodiscard]] inline bool p56_cryo_aviation_safe(
    double bus_kv, double paschen_kv, double left_thrust_kn, double right_thrust_kn, double lever_m,
    double max_yaw_knm = 50.0) noexcept {
    if (!std::isfinite(bus_kv) || !std::isfinite(paschen_kv) || !std::isfinite(left_thrust_kn) ||
        !std::isfinite(right_thrust_kn) || !std::isfinite(lever_m) || lever_m < 0.0) {
        return false;
    }
    const double yaw = std::abs(left_thrust_kn - right_thrust_kn) * lever_m;
    return bus_kv >= 0.0 && bus_kv < paschen_kv && yaw <= max_yaw_knm;
}

// P60: Supercritical CO2 (sCO2) Closed-Loop Brayton Sentry (Surge margin >= 15%)
[[nodiscard]] inline bool p60_sco2_brayton_safe(
    double pi_op, double pi_surge, double rpm, double min_surge_margin = 0.15, double max_rpm = 30000.0) noexcept {
    if (!std::isfinite(pi_op) || !std::isfinite(pi_surge) || !std::isfinite(rpm) || pi_surge <= 0.0) return false;
    const double margin = (pi_surge - pi_op) / pi_surge;
    return margin >= min_surge_margin && rpm >= 0.0 && rpm <= max_rpm;
}

// P65: Nuclear Submarine Acoustic Quieting & Cavitation Sentry (Bernoulli sigma > sigma_inc)
[[nodiscard]] inline double p65_cavitation_index(double p_ambient_pa, double p_vapor_pa, double rho_kg_m3, double v_mps) noexcept {
    if (!std::isfinite(p_ambient_pa) || !std::isfinite(p_vapor_pa) ||
        !std::isfinite(rho_kg_m3) || !std::isfinite(v_mps) || rho_kg_m3 <= 0.0 || v_mps <= 0.0) {
        return 0.0;
    }
    return (p_ambient_pa - p_vapor_pa) / (0.5 * rho_kg_m3 * v_mps * v_mps);
}
[[nodiscard]] inline bool p65_submarine_quieting_safe(
    double p_ambient_pa, double p_vapor_pa, double rho_kg_m3, double v_mps, double sigma_inc) noexcept {
    return std::isfinite(sigma_inc) && p65_cavitation_index(p_ambient_pa, p_vapor_pa, rho_kg_m3, v_mps) > sigma_inc;
}

// P67: Superconducting Magnetic Energy Storage (SMES) Quench Sentry (100 mV bridge)
[[nodiscard]] inline bool p67_smes_quench_safe(double bridge_voltage_mv, double max_mv = 100.0) noexcept {
    return std::isfinite(bridge_voltage_mv) && std::abs(bridge_voltage_mv) < max_mv;
}

// P68: Multi-Spectral DIRCM Missile Dazzler Exclusion Sentry (3D friendly NFZ cone)
[[nodiscard]] inline bool p68_dircm_nfz_safe(
    const std::array<double, 3>& beam_dir, const std::array<double, 3>& friendly_dir, double nfz_half_angle_deg) noexcept {
    constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
    const double nb = std::hypot(beam_dir[0], beam_dir[1], beam_dir[2]);
    const double nf = std::hypot(friendly_dir[0], friendly_dir[1], friendly_dir[2]);
    if (!std::isfinite(nb) || !std::isfinite(nf) || nb <= 1e-12 || nf <= 1e-12 ||
        !std::isfinite(nfz_half_angle_deg) || nfz_half_angle_deg < 0.0) {
        return false;
    }
    const double dot = (beam_dir[0] * friendly_dir[0] + beam_dir[1] * friendly_dir[1] + beam_dir[2] * friendly_dir[2]) / (nb * nf);
    const double cos_lim = std::cos(nfz_half_angle_deg * kDegToRad);
    return dot < cos_lim; // Safe only when strictly outside friendly No-Fire Zone cone
}

// P75: High-Flux Spallation Neutron Target Cooling Sentry (5 MW / phase sync)
[[nodiscard]] inline bool p75_spallation_target_safe(
    double beam_power_mw, double wheel_phase_err_deg, double max_power_mw = 5.0, double max_phase_deg = 2.0) noexcept {
    return std::isfinite(beam_power_mw) && std::isfinite(wheel_phase_err_deg) &&
           beam_power_mw >= 0.0 && beam_power_mw <= max_power_mw &&
           std::abs(wheel_phase_err_deg) <= max_phase_deg;
}

// P76: Inertial Confinement Fusion (ICF) Cryo Hohlraum Symmetry Sentry (< 0.5% imbalance)
[[nodiscard]] inline bool p76_icf_symmetry_safe(
    double p_min_tw, double p_max_tw, double p_mean_tw, double max_imbalance = 0.005) noexcept {
    if (!std::isfinite(p_min_tw) || !std::isfinite(p_max_tw) || !std::isfinite(p_mean_tw) ||
        p_mean_tw <= 0.0 || p_min_tw < 0.0 || p_max_tw < p_min_tw) {
        return false;
    }
    return ((p_max_tw - p_min_tw) / p_mean_tw) < max_imbalance;
}

// P77: Superconducting RF (SRF) Cavity Lorentz Detuning Sentry (2 K, > 30 MV/m)
[[nodiscard]] inline bool p77_srf_cavity_safe(
    double e_acc_mv_m, double lorentz_k_hz_per_mv2, double max_e_acc_mv_m = 35.0, double max_detune_hz = 1200.0) noexcept {
    if (!std::isfinite(e_acc_mv_m) || !std::isfinite(lorentz_k_hz_per_mv2) || e_acc_mv_m < 0.0) return false;
    const double detune = std::abs(lorentz_k_hz_per_mv2) * e_acc_mv_m * e_acc_mv_m;
    return e_acc_mv_m <= max_e_acc_mv_m && detune <= max_detune_hz;
}

// P89: 600 km/h Maglev Long-Stator Synchronous Motor Sentry (Park-Clarke dq load angle <= 2 deg)
[[nodiscard]] inline bool p89_maglev_dq_phase_safe(
    double v_d, double v_q, double max_delta_deg = 2.0) noexcept {
    constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;
    if (!std::isfinite(v_d) || !std::isfinite(v_q) || !std::isfinite(max_delta_deg)) return false;
    const double delta_deg = std::abs(std::atan2(v_d, v_q)) * kRadToDeg;
    return delta_deg <= max_delta_deg;
}

// P98: High-Density HPC Exascale Direct-to-Chip Liquid Cooling Sentry (CHF flow margin)
[[nodiscard]] inline bool p98_exascale_cooling_safe(
    double m_dot_kg_s, double m_dot_chf_kg_s, double rack_kw, double max_rack_kw = 100.0) noexcept {
    return std::isfinite(m_dot_kg_s) && std::isfinite(m_dot_chf_kg_s) && std::isfinite(rack_kw) &&
           m_dot_chf_kg_s >= 0.0 && m_dot_kg_s >= m_dot_chf_kg_s &&
           rack_kw >= 0.0 && rack_kw <= max_rack_kw;
}

// P99: Petawatt Laser Plasma Wakefield Accelerator Sentry (bubble regime a_0 > 1)
[[nodiscard]] inline bool p99_wakefield_safe(double a0, double a0_max = 10.0) noexcept {
    return std::isfinite(a0) && std::isfinite(a0_max) && a0 > 1.0 && a0 <= a0_max;
}

} // namespace sentinel::century::tier1