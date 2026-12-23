#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

namespace sentinel::century::tier3 {

// P09: Autonomous RL Resonance Fuzzing & Causal Exploit Clamp Check
[[nodiscard]] inline bool p09_fuzz_campaign_bounded(
    double reward_divergence, uint32_t crashes_found, bool auto_clamp_verified,
    double max_divergence = 10.0) noexcept {
    return std::isfinite(reward_divergence) && std::isfinite(max_divergence) && max_divergence >= 0.0 &&
           reward_divergence >= 0.0 && reward_divergence <= max_divergence &&
           (crashes_found == 0U || auto_clamp_verified);
}

// P15: Generative Physics-Compliant Deception Twin Residual Check (RK4 fidelity)
[[nodiscard]] inline bool p15_deception_twin_consistent(
    double twin_state, double expected_rk4_state, double max_residual = 0.5) noexcept {
    return std::isfinite(twin_state) && std::isfinite(expected_rk4_state) &&
           std::isfinite(max_residual) && max_residual >= 0.0 &&
           std::abs(twin_state - expected_rk4_state) <= max_residual;
}

// P21: Cold-Chain Cryogenic & mRNA Biomanufacturing Sentry (-80 to -196 C)
[[nodiscard]] inline bool p21_mrna_cryo_safe(
    double temp_c, double temp_rate_c_min,
    double min_c = -196.0, double max_c = -70.0, double max_rise_c_min = 0.5) noexcept {
    return std::isfinite(temp_c) && std::isfinite(temp_rate_c_min) &&
           std::isfinite(min_c) && std::isfinite(max_c) && std::isfinite(max_rise_c_min) &&
           min_c <= max_c && temp_c >= min_c && temp_c <= max_c && temp_rate_c_min <= max_rise_c_min;
}

// P26: Enhanced Geothermal (EGS) Induced-Seismicity Hydraulic Barrier (Coulomb Failure Stress)
[[nodiscard]] inline double p26_coulomb_failure_stress(
    double delta_shear_mpa, double mu_friction, double delta_normal_mpa, double delta_pore_mpa) noexcept {
    return delta_shear_mpa - mu_friction * (delta_normal_mpa - delta_pore_mpa);
}
[[nodiscard]] inline bool p26_egs_seismicity_safe(
    double delta_shear_mpa, double mu_friction, double delta_normal_mpa, double delta_pore_mpa,
    double local_mag_ml, double max_cfs_mpa = 0.1, double max_ml = 3.5) noexcept {
    if (!std::isfinite(delta_shear_mpa) || !std::isfinite(mu_friction) ||
        !std::isfinite(delta_normal_mpa) || !std::isfinite(delta_pore_mpa) ||
        !std::isfinite(local_mag_ml) || !std::isfinite(max_cfs_mpa) || !std::isfinite(max_ml)) {
        return false;
    }
    const double cfs = p26_coulomb_failure_stress(delta_shear_mpa, mu_friction, delta_normal_mpa, delta_pore_mpa);
    return std::isfinite(cfs) && cfs <= max_cfs_mpa && local_mag_ml < max_ml;
}

// P28: Space Situational Awareness & Debris Collision Shield (CCSDS 508.0-B CDM)
[[nodiscard]] inline bool p28_cdm_conjunction_safe(
    double miss_distance_km, double collision_prob,
    double min_miss_km = 1.0, double max_pc = 1e-4) noexcept {
    return std::isfinite(miss_distance_km) && std::isfinite(collision_prob) &&
           std::isfinite(min_miss_km) && std::isfinite(max_pc) &&
           min_miss_km >= 0.0 && max_pc >= 0.0 &&
           miss_distance_km >= min_miss_km && collision_prob >= 0.0 && collision_prob <= max_pc;
}

// P33: Abyssal Deep-Sea Mining Crawler & Hydraulic Riser VIV Sentry
[[nodiscard]] inline bool p33_abyssal_riser_safe(
    double viv_amplitude_m, double slurry_density_kg_m3,
    double max_viv_m = 0.8, double max_density_kg_m3 = 1450.0) noexcept {
    return std::isfinite(viv_amplitude_m) && std::isfinite(slurry_density_kg_m3) &&
           std::isfinite(max_viv_m) && std::isfinite(max_density_kg_m3) &&
           max_viv_m >= 0.0 && max_density_kg_m3 >= 1000.0 &&
           viv_amplitude_m >= 0.0 && viv_amplitude_m <= max_viv_m &&
           slurry_density_kg_m3 >= 1000.0 && slurry_density_kg_m3 <= max_density_kg_m3;
}

// P35: Planetary Defense Asteroid Deflection B-Plane Guard (P_impact <= 1e-6)
[[nodiscard]] inline bool p35_planetary_defense_safe(
    double impact_prob, double b_plane_sigma_margin,
    double max_prob = 1e-6, double min_sigma = 3.0) noexcept {
    return std::isfinite(impact_prob) && std::isfinite(b_plane_sigma_margin) &&
           std::isfinite(max_prob) && std::isfinite(min_sigma) &&
           max_prob >= 0.0 && min_sigma >= 0.0 &&
           impact_prob >= 0.0 && impact_prob <= max_prob && b_plane_sigma_margin >= min_sigma;
}

// P37: Small Modular Reactor (SMR) Passive Decay-Heat Buoyancy Sentry
[[nodiscard]] inline bool p37_smr_decay_heat_safe(
    double rayleigh_num, double clad_temp_c,
    double min_rayleigh = 1e5, double max_clad_c = 1200.0) noexcept {
    return std::isfinite(rayleigh_num) && std::isfinite(clad_temp_c) &&
           std::isfinite(min_rayleigh) && std::isfinite(max_clad_c) &&
           min_rayleigh >= 0.0 && max_clad_c >= 0.0 &&
           rayleigh_num >= min_rayleigh && clad_temp_c >= 0.0 && clad_temp_c <= max_clad_c;
}

// P44: Autonomous Deep-Space Lander Hazard Detection & Descent Sentry (slope <= 8 deg)
[[nodiscard]] inline bool p44_lander_descent_safe(
    double terrain_slope_deg, double vertical_speed_mps,
    double max_slope_deg = 8.0, double max_vs_mps = 2.0) noexcept {
    return std::isfinite(terrain_slope_deg) && std::isfinite(vertical_speed_mps) &&
           std::isfinite(max_slope_deg) && std::isfinite(max_vs_mps) &&
           max_slope_deg >= 0.0 && max_vs_mps >= 0.0 &&
           terrain_slope_deg >= 0.0 && terrain_slope_deg <= max_slope_deg &&
           std::abs(vertical_speed_mps) <= max_vs_mps;
}

// P48: Continuous Biopharmaceutical Perfusion Bioreactor Sentry (Monod kinetics)
[[nodiscard]] inline double p48_monod_growth_rate(double mu_max, double substrate_g_l, double ks_g_l) noexcept {
    if (!std::isfinite(mu_max) || !std::isfinite(substrate_g_l) || !std::isfinite(ks_g_l) ||
        mu_max < 0.0 || substrate_g_l < 0.0 || ks_g_l <= 0.0) {
        return -1.0;
    }
    const double mu = mu_max * (substrate_g_l / (ks_g_l + substrate_g_l));
    return std::isfinite(mu) ? mu : -1.0;
}
[[nodiscard]] inline bool p48_bioreactor_safe(
    double dissolved_o2_pct, double mu_max, double substrate_g_l, double ks_g_l,
    double min_do_pct = 20.0, double max_mu = 1.5) noexcept {
    const double mu = p48_monod_growth_rate(mu_max, substrate_g_l, ks_g_l);
    return std::isfinite(dissolved_o2_pct) && std::isfinite(min_do_pct) && std::isfinite(max_mu) &&
           min_do_pct >= 0.0 && max_mu >= 0.0 &&
           dissolved_o2_pct >= min_do_pct && dissolved_o2_pct <= 100.0 &&
           mu >= 0.0 && mu <= max_mu;
}

// P50: Sovereign Foundation AI Model Weight Invariant & Backdoor Guard (Power-Iteration sigma_max)
[[nodiscard]] inline double p50_estimate_spectral_norm(
    std::span<const float> row_major_w, size_t rows, size_t cols, int iters = 20) noexcept {
    constexpr size_t kMaxDim = 64;
    if (rows == 0 || cols == 0 || rows > kMaxDim || cols > kMaxDim ||
        iters <= 0 || row_major_w.size() != rows * cols) {
        return -1.0;
    }
    std::array<double, kMaxDim> v{};
    std::array<double, kMaxDim> u{};
    const double init = 1.0 / std::sqrt(static_cast<double>(cols));
    for (size_t j = 0; j < cols; ++j) v[j] = init;

    double sigma = 0.0;
    for (int it = 0; it < iters; ++it) {
        double u_sq = 0.0;
        for (size_t i = 0; i < rows; ++i) {
            double acc = 0.0;
            for (size_t j = 0; j < cols; ++j) {
                const float w = row_major_w[i * cols + j];
                if (!std::isfinite(w)) return -1.0;
                acc += static_cast<double>(w) * v[j];
            }
            u[i] = acc;
            u_sq += acc * acc;
        }
        if (!std::isfinite(u_sq)) return -1.0;
        sigma = std::sqrt(u_sq);
        if (sigma <= 1e-15) return 0.0;

        double v_sq = 0.0;
        for (size_t j = 0; j < cols; ++j) {
            double acc = 0.0;
            for (size_t i = 0; i < rows; ++i) {
                acc += static_cast<double>(row_major_w[i * cols + j]) * u[i];
            }
            v[j] = acc;
            v_sq += acc * acc;
        }
        if (!std::isfinite(v_sq)) return -1.0;
        const double v_norm = std::sqrt(v_sq);
        if (v_norm <= 1e-15) return 0.0;
        for (size_t j = 0; j < cols; ++j) v[j] /= v_norm;
    }
    return std::isfinite(sigma) ? sigma : -1.0;
}
[[nodiscard]] inline bool p50_model_weight_safe(
    std::span<const float> row_major_w, size_t rows, size_t cols, double max_sigma = 5.0) noexcept {
    const double sigma = p50_estimate_spectral_norm(row_major_w, rows, cols);
    return std::isfinite(sigma) && std::isfinite(max_sigma) && max_sigma >= 0.0 &&
           sigma >= 0.0 && sigma <= max_sigma;
}

// P52: Lunar Surface Nuclear Fission Power (Kilopower / NaK heat-pipe Stirling)
[[nodiscard]] inline bool p52_lunar_fission_safe(
    double core_temp_k, double nak_pipe_delta_k, double max_core_k = 1100.0, double max_delta_k = 45.0) noexcept {
    return std::isfinite(core_temp_k) && std::isfinite(nak_pipe_delta_k) &&
           std::isfinite(max_core_k) && std::isfinite(max_delta_k) &&
           max_core_k >= 0.0 && max_delta_k >= 0.0 &&
           core_temp_k >= 0.0 && core_temp_k <= max_core_k &&
           std::abs(nak_pipe_delta_k) <= max_delta_k;
}

// P55: Industrial Continuous Biorefinery & SAF Fermentation Guard (Luedeking-Piret)
[[nodiscard]] inline bool p55_saf_biorefinery_safe(
    double alpha_lp, double beta_lp, double dx_dt, double x_biomass, double max_prod_rate = 50.0) noexcept {
    if (!std::isfinite(alpha_lp) || !std::isfinite(beta_lp) || !std::isfinite(dx_dt) ||
        !std::isfinite(x_biomass) || !std::isfinite(max_prod_rate) ||
        max_prod_rate < 0.0 || x_biomass < 0.0) {
        return false;
    }
    const double dp_dt = alpha_lp * dx_dt + beta_lp * x_biomass;
    return std::isfinite(dp_dt) && std::abs(dp_dt) <= max_prod_rate;
}

// P59: HAPS Stratospheric Solar Flight Sentry (flutter & diurnal potential envelope)
[[nodiscard]] inline bool p59_haps_flight_safe(
    double altitude_ft, double flutter_damping_ratio,
    double min_ft = 60000.0, double max_ft = 75000.0, double min_damping = 0.05) noexcept {
    return std::isfinite(altitude_ft) && std::isfinite(flutter_damping_ratio) &&
           std::isfinite(min_ft) && std::isfinite(max_ft) && std::isfinite(min_damping) &&
           min_ft <= max_ft && altitude_ft >= min_ft && altitude_ft <= max_ft &&
           flutter_damping_ratio >= min_damping;
}

// P62: Planetary ISRU Reactor Sentry (800 C SOEC / Sabatier Nernst voltage margin)
[[nodiscard]] inline double p62_nernst_voltage_v(double e0_v, double temp_k, double q_ratio, double n_electrons = 2.0) noexcept {
    constexpr double kR = 8.314462618;
    constexpr double kF = 96485.33212;
    if (!std::isfinite(e0_v) || !std::isfinite(temp_k) || !std::isfinite(q_ratio) ||
        !std::isfinite(n_electrons) || temp_k <= 0.0 || q_ratio <= 0.0 || n_electrons <= 0.0) {
        return -1.0;
    }
    const double v = e0_v - ((kR * temp_k) / (n_electrons * kF)) * std::log(q_ratio);
    return std::isfinite(v) ? v : -1.0;
}
[[nodiscard]] inline bool p62_isru_reactor_safe(
    double temp_c, double nernst_v, double max_temp_c = 850.0, double max_v = 1.6) noexcept {
    return std::isfinite(temp_c) && std::isfinite(nernst_v) &&
           std::isfinite(max_temp_c) && std::isfinite(max_v) &&
           max_temp_c >= 0.0 && max_v >= 0.0 &&
           temp_c >= 0.0 && temp_c <= max_temp_c && nernst_v >= 0.0 && nernst_v <= max_v;
}

// P63: Space Telescope Segmented Mirror Active Wavefront Sentry (< 2 nm piston error)
[[nodiscard]] inline bool p63_mirror_cophasing_safe(double piston_err_nm, double max_err_nm = 2.0) noexcept {
    return std::isfinite(piston_err_nm) && std::isfinite(max_err_nm) && max_err_nm >= 0.0 &&
           std::abs(piston_err_nm) <= max_err_nm;
}

// P64: High-Yield Biopharmaceutical Vacuum Lyophilization Sentry (Pikal-Roy Tg' margin)
[[nodiscard]] inline bool p64_lyophilization_safe(double product_temp_c, double tg_prime_c, double min_margin_c = 2.0) noexcept {
    return std::isfinite(product_temp_c) && std::isfinite(tg_prime_c) && std::isfinite(min_margin_c) &&
           (tg_prime_c - product_temp_c) >= min_margin_c;
}

// P78: Nuclear Spent-Fuel Pool Passive Natural Circulation Sentry (h >= 7.0 m)
[[nodiscard]] inline bool p78_spent_fuel_pool_safe(double water_level_m, double void_fraction, double min_level_m = 7.0) noexcept {
    return std::isfinite(water_level_m) && std::isfinite(void_fraction) && std::isfinite(min_level_m) &&
           min_level_m >= 0.0 && water_level_m >= min_level_m &&
           void_fraction >= 0.0 && void_fraction < 0.05;
}

// P94: Robotic Cell Culture Automated Incubator Sentry (37.0 +/- 0.1 C, 5.0 +/- 0.2% CO2)
[[nodiscard]] inline bool p94_incubator_safe(double temp_c, double co2_pct) noexcept {
    return std::isfinite(temp_c) && std::isfinite(co2_pct) &&
           std::abs(temp_c - 37.0) <= 0.1 && std::abs(co2_pct - 5.0) <= 0.2;
}

} // namespace sentinel::century::tier3
