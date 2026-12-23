#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>

namespace sentinel::century::frontier {

// F1 (Scen 51): Neuro-Symbolic CBF Learning Gate (neural score gated by hard barrier h >= 0)
[[nodiscard]] inline bool f1_neuro_symbolic_cbf_pass(double neural_risk, double barrier_h, double risk_tau = 0.5) noexcept {
    return std::isfinite(neural_risk) && std::isfinite(barrier_h) && std::isfinite(risk_tau) &&
           neural_risk < risk_tau && barrier_h >= 0.0;
}

// F2 (Scen 58): Causal DAG Sensor Fault vs. Attack Disentangler
enum class CausalDiagnosis : uint8_t { BENIGN = 0, SENSOR_FAULT = 1, CYBER_ATTACK = 2, INVALID = 3 };
[[nodiscard]] inline CausalDiagnosis f2_disentangle_fault_vs_attack(
    double physical_residual, double causal_intervention_effect, double tau_res = 0.5, double tau_int = 0.35) noexcept {
    if (!std::isfinite(physical_residual) || !std::isfinite(causal_intervention_effect) ||
        !std::isfinite(tau_res) || !std::isfinite(tau_int)) {
        return CausalDiagnosis::INVALID;
    }
    if (physical_residual < tau_res) return CausalDiagnosis::BENIGN;
    return (causal_intervention_effect >= tau_int) ? CausalDiagnosis::CYBER_ATTACK : CausalDiagnosis::SENSOR_FAULT;
}

// F3 (Scen 73): Topological Persistent Homology Intrusion Sentry (Betti delta beta_0, beta_1)
[[nodiscard]] inline bool f3_betti_persistence_safe(int32_t d_beta0, int32_t d_beta1, int32_t max_delta = 1) noexcept {
    if (max_delta < 0) return false;
    const int64_t b0 = static_cast<int64_t>(d_beta0);
    const int64_t b1 = static_cast<int64_t>(d_beta1);
    const int64_t lim = static_cast<int64_t>(max_delta);
    const int64_t a0 = (b0 < 0) ? -b0 : b0;
    const int64_t a1 = (b1 < 0) ? -b1 : b1;
    return a0 <= lim && a1 <= lim;
}

// F4 (Scen 56): Spatiotemporal 9-Node Substation GNN Smoothness Check
[[nodiscard]] inline bool f4_gnn_laplacian_safe(double dirichlet_energy, double max_energy = 1.5) noexcept {
    return std::isfinite(dirichlet_energy) && std::isfinite(max_energy) && max_energy >= 0.0 &&
           dirichlet_energy >= 0.0 && dirichlet_energy <= max_energy;
}

// F5 (Scen 61): Physics-Informed Neural Network (PINN) PDE Residual Gate
[[nodiscard]] inline bool f5_pinn_pde_residual_safe(double pde_residual_l2, double max_res = 1e-2) noexcept {
    return std::isfinite(pde_residual_l2) && std::isfinite(max_res) && max_res >= 0.0 &&
           pde_residual_l2 >= 0.0 && pde_residual_l2 <= max_res;
}

// F6 (Scen 62): Fourier Neural Operator (FNO) Spectral Energy Bound
[[nodiscard]] inline bool f6_fno_spectral_safe(std::span<const float> mode_amps, float max_energy = 50.0f) noexcept {
    if (mode_amps.empty() || !std::isfinite(max_energy) || max_energy < 0.0f) return false;
    double e = 0.0;
    for (float a : mode_amps) {
        if (!std::isfinite(a)) return false;
        e += static_cast<double>(a) * static_cast<double>(a);
        if (!std::isfinite(e)) return false;
    }
    return e <= static_cast<double>(max_energy);
}

// F7 (Scen 63): Deep Koopman Operator Linear Evolution Residual Gate
[[nodiscard]] inline bool f7_koopman_linear_safe(double latent_pred_err, double max_err = 0.15) noexcept {
    return std::isfinite(latent_pred_err) && std::isfinite(max_err) && max_err >= 0.0 &&
           latent_pred_err >= 0.0 && latent_pred_err <= max_err;
}

// F8 (Scen 72): Wavelet & Spectral Harmonic Autoencoder THD Gate (IEEE 519 <= 5%)
[[nodiscard]] inline bool f8_wavelet_thd_safe(double thd_pct, double max_thd_pct = 5.0) noexcept {
    return std::isfinite(thd_pct) && std::isfinite(max_thd_pct) && max_thd_pct >= 0.0 &&
           thd_pct >= 0.0 && thd_pct <= max_thd_pct;
}

// F9 (Scen 57): Packet-MAE Multi-Protocol Byte Transformer Reconstruction Gate
[[nodiscard]] inline bool f9_packet_mae_safe(double mae_loss, double tau_mae = 0.25) noexcept {
    return std::isfinite(mae_loss) && std::isfinite(tau_mae) && tau_mae >= 0.0 &&
           mae_loss >= 0.0 && mae_loss <= tau_mae;
}

// F10 (Scen 59): Multimodal Cross-Bus InfoNCE Vision-Network Cosine Interlock
[[nodiscard]] inline bool f10_crossbus_infonce_safe(double cosine_sim, double min_sim = 0.70) noexcept {
    return std::isfinite(cosine_sim) && std::isfinite(min_sim) &&
           cosine_sim >= min_sim && cosine_sim <= 1.0001;
}

// F11 (Scen 60): Safe RL UAV/Surgical Action Shield (project policy output into [u_min, u_max])
[[nodiscard]] inline double f11_saferl_shield_action(double u_policy, double u_min, double u_max) noexcept {
    if (!std::isfinite(u_policy) || !std::isfinite(u_min) || !std::isfinite(u_max) || u_min > u_max) {
        return 0.0;
    }
    return std::clamp(u_policy, u_min, u_max);
}

// F12 (Scen 64): Continuous-Time Liquid State-Space Model PTP Jitter Decay
[[nodiscard]] inline double f12_liquid_ssm_decay(double dt_s, double tau_s) noexcept {
    if (!std::isfinite(dt_s) || !std::isfinite(tau_s) || dt_s < 0.0 || tau_s <= 0.0) return 0.0;
    return std::exp(-dt_s / tau_s);
}

// F13 (Scen 65): Physics-Constrained Tabular Denoising Diffusion Envelope Gate
[[nodiscard]] inline bool f13_physics_diffusion_sample_valid(double val, double phys_lo, double phys_hi) noexcept {
    return std::isfinite(val) && std::isfinite(phys_lo) && std::isfinite(phys_hi) &&
           phys_lo <= phys_hi && val >= phys_lo && val <= phys_hi;
}

// F14 (Scen 66): Safety-Bounded Test-Time Training (TTT) Weight-Drift Gate
[[nodiscard]] inline bool f14_ttt_update_allowed(double weight_delta_l2, double barrier_h, double max_delta = 0.05) noexcept {
    return std::isfinite(weight_delta_l2) && std::isfinite(barrier_h) &&
           std::isfinite(max_delta) && max_delta >= 0.0 &&
           weight_delta_l2 >= 0.0 && weight_delta_l2 <= max_delta && barrier_h >= 0.0;
}

} // namespace sentinel::century::frontier
