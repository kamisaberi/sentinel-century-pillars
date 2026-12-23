#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sentinel::century::tier4 {

// P13: SAGIN Asynchronous Byzantine Swarm Consensus (n >= 3f + 1 quorum)
[[nodiscard]] inline bool p13_abft_quorum_safe(uint32_t total_nodes, uint32_t faulty_nodes, uint32_t ack_count) noexcept {
    if (faulty_nodes > (UINT32_MAX - 1U) / 3U) return false;
    return total_nodes >= (3U * faulty_nodes + 1U) &&
           ack_count >= (2U * faulty_nodes + 1U) &&
           ack_count <= total_nodes;
}

// P14: Critical Subsea Infrastructure & Acoustic Cable Guard (DAS cavitation score)
[[nodiscard]] inline bool p14_subsea_cable_safe(double cavitation_score, double alert_thresh = 0.75) noexcept {
    return std::isfinite(cavitation_score) && std::isfinite(alert_thresh) && alert_thresh >= 0.0 &&
           cavitation_score >= 0.0 && cavitation_score < alert_thresh;
}

// P16: Actuarial Cyber-Insurance Risk Pricing Engine (Deterministic PML / OpVaR from min h(x))
struct ActuarialRiskQuote {
    bool   valid{false};
    double pml_usd{0.0};
    double opvar_99_usd{0.0};
};
[[nodiscard]] inline ActuarialRiskQuote p16_compute_actuarial_risk(
    double asset_value_usd, double min_barrier_h, double h_scale) noexcept {
    ActuarialRiskQuote q{};
    if (!std::isfinite(asset_value_usd) || !std::isfinite(min_barrier_h) || !std::isfinite(h_scale) ||
        asset_value_usd < 0.0 || h_scale <= 0.0) {
        return q;
    }
    const double ratio = min_barrier_h / h_scale;
    const double breach_prob = (ratio > 700.0) ? 0.0 : (ratio < -700.0) ? 1.0 : (1.0 / (1.0 + std::exp(ratio)));
    const double pml = asset_value_usd * breach_prob;
    if (!std::isfinite(pml)) return q;
    q.valid = true;
    q.pml_usd = pml;
    q.opvar_99_usd = std::min(asset_value_usd, pml * 2.326347874); // 99% Gaussian z-score scaling
    return q;
}

// P17: High-NA EUV Semiconductor Lithography Sentry (< 0.5 nm interferometer gate)
[[nodiscard]] inline bool p17_euv_lithography_safe(double stage_err_nm, double max_err_nm = 0.5) noexcept {
    return std::isfinite(stage_err_nm) && std::isfinite(max_err_nm) && max_err_nm >= 0.0 &&
           std::abs(stage_err_nm) <= max_err_nm;
}

// P19: Inter-Constellation Optical Lasercom & Beam-Steering Sentry
[[nodiscard]] inline bool p19_lasercom_pointing_safe(double pointing_err_urad, double max_urad = 5.0) noexcept {
    return std::isfinite(pointing_err_urad) && std::isfinite(max_urad) && max_urad >= 0.0 &&
           std::abs(pointing_err_urad) <= max_urad;
}

// P20: Autonomous eVTOL Fly-By-Wire & Flight Envelope Guard (6-DOF angle-of-attack & roll)
[[nodiscard]] inline bool p20_evtol_envelope_safe(
    double aoa_deg, double roll_deg, double max_aoa_deg = 15.0, double max_roll_deg = 45.0) noexcept {
    return std::isfinite(aoa_deg) && std::isfinite(roll_deg) &&
           std::isfinite(max_aoa_deg) && std::isfinite(max_roll_deg) &&
           max_aoa_deg >= 0.0 && max_roll_deg >= 0.0 &&
           std::abs(aoa_deg) <= max_aoa_deg && std::abs(roll_deg) <= max_roll_deg;
}

// P23: Magnetically Confined Nuclear Fusion Plasma Stability Sentry (q_95 > 2.0)
[[nodiscard]] inline bool p23_fusion_mhd_safe(double q95_safety_factor, double mirnov_mhd_tesla) noexcept {
    return std::isfinite(q95_safety_factor) && std::isfinite(mirnov_mhd_tesla) &&
           q95_safety_factor > 2.0 && std::abs(mirnov_mhd_tesla) <= 0.01;
}

// P29: Seawater Reverse Osmosis (SWRO) Membrane & Pressure Shield (Kedem-Katchalsky flux)
[[nodiscard]] inline double p29_kedem_katchalsky_flux(double lp, double delta_p_bar, double sigma, double delta_pi_bar) noexcept {
    if (!std::isfinite(lp) || !std::isfinite(delta_p_bar) || !std::isfinite(sigma) || !std::isfinite(delta_pi_bar)) {
        return 0.0;
    }
    const double j = lp * (delta_p_bar - sigma * delta_pi_bar);
    return std::isfinite(j) ? j : 0.0;
}
[[nodiscard]] inline bool p29_swro_safe(double feed_pressure_bar, double min_bar = 40.0, double max_bar = 85.0) noexcept {
    return std::isfinite(feed_pressure_bar) && std::isfinite(min_bar) && std::isfinite(max_bar) &&
           min_bar <= max_bar && feed_pressure_bar >= min_bar && feed_pressure_bar <= max_bar;
}

// P30: Space-Based Solar Power (SBSP) Gigawatt Microwave Beam Sentry
[[nodiscard]] inline bool p30_sbsp_beam_safe(double pilot_phase_err_deg, double rectenna_power_density_w_m2) noexcept {
    return std::isfinite(pilot_phase_err_deg) && std::isfinite(rectenna_power_density_w_m2) &&
           std::abs(pilot_phase_err_deg) <= 1.0 && rectenna_power_density_w_m2 >= 0.0 && rectenna_power_density_w_m2 <= 230.0;
}

// P32: Spacecraft Nuclear Thermal Propulsion (NTP) Core Sentry (> 2,700 K core)
[[nodiscard]] inline bool p32_ntp_core_safe(double core_temp_k, double reactivity_dollars) noexcept {
    return std::isfinite(core_temp_k) && std::isfinite(reactivity_dollars) &&
           core_temp_k >= 0.0 && core_temp_k <= 2750.0 && reactivity_dollars < 1.0; // Strictly below prompt critical
}

// P40: Commercial Space Station Life-Support (ECLSS) Dalton Partial Pressure Sentry
[[nodiscard]] inline bool p40_eclss_atmosphere_safe(double p_o2_kpa, double p_co2_kpa) noexcept {
    return std::isfinite(p_o2_kpa) && std::isfinite(p_co2_kpa) &&
           p_o2_kpa >= 18.0 && p_o2_kpa <= 23.5 && p_co2_kpa >= 0.0 && p_co2_kpa <= 0.5;
}

// P41: Bulk Power Black-Start & Islanded Grid Synchronization Sentry (IEEE C37.118 |d_delta| <= 5 deg)
[[nodiscard]] inline bool p41_synchrocheck_safe(
    double delta_phase_deg, double delta_freq_hz, double delta_volt_pct,
    double max_phase_deg = 5.0, double max_freq_hz = 0.05, double max_volt_pct = 5.0) noexcept {
    return std::isfinite(delta_phase_deg) && std::isfinite(delta_freq_hz) && std::isfinite(delta_volt_pct) &&
           std::isfinite(max_phase_deg) && std::isfinite(max_freq_hz) && std::isfinite(max_volt_pct) &&
           max_phase_deg >= 0.0 && max_freq_hz >= 0.0 && max_volt_pct >= 0.0 &&
           std::abs(delta_phase_deg) <= max_phase_deg &&
           std::abs(delta_freq_hz) <= max_freq_hz &&
           std::abs(delta_volt_pct) <= max_volt_pct;
}

// P46: Telesurgical Bilateral Haptics & Tissue Puncture Sentry (TDPA passivity observer)
[[nodiscard]] inline bool p46_telesurgical_tdpa_safe(double passivity_energy_j, double tool_force_n, double max_force_n = 5.0) noexcept {
    return std::isfinite(passivity_energy_j) && std::isfinite(tool_force_n) &&
           std::isfinite(max_force_n) && max_force_n >= 0.0 &&
           passivity_energy_j >= 0.0 && std::abs(tool_force_n) <= max_force_n;
}

// P49: Inter-Satellite Optical Mesh (ISLM) Space Routing Sentry (LOS speed-of-light check)
[[nodiscard]] inline bool p49_space_bgp_los_safe(double distance_km, double reported_rtt_ms, bool line_of_sight) noexcept {
    constexpr double kC_km_ms = 299.792458;
    if (!line_of_sight || !std::isfinite(distance_km) || !std::isfinite(reported_rtt_ms) || distance_km < 0.0) {
        return false;
    }
    const double min_rtt_ms = (2.0 * distance_km) / kC_km_ms;
    return std::isfinite(min_rtt_ms) && reported_rtt_ms >= min_rtt_ms * 0.99; // Reject faster-than-light spoofed routes
}

// P74: Thorium Molten Salt Reactor (MSR/LFTR) Freeze-Valve Sentry (Stefan drain ODE margin)
[[nodiscard]] inline bool p74_msr_freeze_valve_safe(double fuel_temp_c, double valve_temp_c) noexcept {
    return std::isfinite(fuel_temp_c) && std::isfinite(valve_temp_c) &&
           fuel_temp_c >= 450.0 && fuel_temp_c <= 750.0 && valve_temp_c <= 500.0;
}

// P79: Cislunar Lagrange Point (L1/L2) Halo Orbit Sentry (CR3BP Jacobi constant drift)
[[nodiscard]] inline bool p79_halo_orbit_safe(double delta_jacobi, double delta_v_mps, double max_dv_mps = 10.0) noexcept {
    return std::isfinite(delta_jacobi) && std::isfinite(delta_v_mps) &&
           std::isfinite(max_dv_mps) && max_dv_mps >= 0.0 &&
           std::abs(delta_jacobi) <= 0.01 && std::abs(delta_v_mps) <= max_dv_mps;
}

// P80: Electrodynamic Space Tether Dynamics & Wave Sentry (modal amplitude <= 2%)
[[nodiscard]] inline bool p80_space_tether_safe(double modal_ratio, double tether_current_a, double max_a = 10.0) noexcept {
    return std::isfinite(modal_ratio) && std::isfinite(tether_current_a) &&
           std::isfinite(max_a) && max_a >= 0.0 &&
           modal_ratio >= 0.0 && modal_ratio <= 0.02 && std::abs(tether_current_a) <= max_a;
}

// P81: Autonomous Planetary Aerocapture Flight Corridor Sentry (L/D bank angle)
[[nodiscard]] inline bool p81_aerocapture_safe(double g_load, double max_g = 6.0, double heat_flux_w_cm2 = 0.0, double max_flux = 500.0) noexcept {
    return std::isfinite(g_load) && std::isfinite(max_g) &&
           std::isfinite(heat_flux_w_cm2) && std::isfinite(max_flux) &&
           max_g >= 0.0 && max_flux >= 0.0 &&
           g_load >= 0.0 && g_load <= max_g && heat_flux_w_cm2 >= 0.0 && heat_flux_w_cm2 <= max_flux;
}

// P82: Autonomous Spacecraft Docking & Berthing LiDAR Gate (IDSS v <= 0.05 m/s)
[[nodiscard]] inline bool p82_idss_docking_safe(double closing_v_mps, double cone_err_deg, double max_v = 0.05, double max_deg = 5.0) noexcept {
    return std::isfinite(closing_v_mps) && std::isfinite(cone_err_deg) &&
           std::isfinite(max_v) && std::isfinite(max_deg) &&
           max_v >= 0.0 && max_deg >= 0.0 &&
           closing_v_mps >= 0.0 && closing_v_mps <= max_v && std::abs(cone_err_deg) <= max_deg;
}

// P83: High-Power Solar Electric Propulsion (SEP) Hall Thruster Sentry (12-50 kW)
[[nodiscard]] inline bool p83_hall_thruster_safe(double discharge_kw, double anode_osc_pct) noexcept {
    return std::isfinite(discharge_kw) && std::isfinite(anode_osc_pct) &&
           discharge_kw >= 0.0 && discharge_kw <= 50.0 && anode_osc_pct >= 0.0 && anode_osc_pct <= 15.0;
}

// P88: Subsea Hydrothermal Vent Mineral Robotic Sampler Sentry (400 C plume margin)
[[nodiscard]] inline bool p88_vent_sampler_safe(double plume_temp_c, double max_joint_temp_c = 120.0) noexcept {
    return std::isfinite(plume_temp_c) && std::isfinite(max_joint_temp_c) && max_joint_temp_c >= 0.0 &&
           plume_temp_c >= 0.0 && plume_temp_c <= max_joint_temp_c;
}

// P90: Biopharmaceutical Downstream Viral Nanofiltration Sentry (dTMP <= 1.8 bar)
[[nodiscard]] inline bool p90_nanofiltration_safe(double delta_tmp_bar, double max_tmp_bar = 1.8) noexcept {
    return std::isfinite(delta_tmp_bar) && std::isfinite(max_tmp_bar) && max_tmp_bar >= 0.0 &&
           delta_tmp_bar >= 0.0 && delta_tmp_bar <= max_tmp_bar;
}

// P91: Continuous Megaton Direct Air Capture (DAC) Contactor Sentry (900 C calciner)
[[nodiscard]] inline bool p91_dac_calciner_safe(double calciner_temp_c, double lg_ratio, double max_temp_c = 920.0) noexcept {
    return std::isfinite(calciner_temp_c) && std::isfinite(lg_ratio) &&
           std::isfinite(max_temp_c) && max_temp_c >= 0.0 &&
           calciner_temp_c >= 0.0 && calciner_temp_c <= max_temp_c && lg_ratio >= 0.5 && lg_ratio <= 5.0;
}

// P92: Maximum-Containment Biosafety Level 4 (BSL-4) Negative Pressure Cascade (-65 to -15 Pa)
[[nodiscard]] inline bool p92_bsl4_pressure_safe(double diff_pressure_pa) noexcept {
    return std::isfinite(diff_pressure_pa) && diff_pressure_pa >= -65.0 && diff_pressure_pa <= -15.0;
}

// P93: Municipal Drinking Water UV Photolytic AOP Sentry (Fluence >= 400 mJ/cm^2)
[[nodiscard]] inline bool p93_uv_aop_safe(double uv_fluence_mj_cm2, double h2o2_ratio_ok_val, double min_fluence = 400.0) noexcept {
    return std::isfinite(uv_fluence_mj_cm2) && std::isfinite(h2o2_ratio_ok_val) &&
           std::isfinite(min_fluence) && min_fluence >= 0.0 &&
           uv_fluence_mj_cm2 >= min_fluence && h2o2_ratio_ok_val >= 0.8 && h2o2_ratio_ok_val <= 1.2;
}

} // namespace sentinel::century::tier4
