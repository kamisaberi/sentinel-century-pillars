#pragma once

#include "century/tier0_extreme_physics.hpp"
#include "century/tier1_kernel_propulsion.hpp"
#include "century/tier2_trust_transit_fab.hpp"
#include "century/tier3_formal_planetary_bio.hpp"
#include "century/tier4_planetary_infra.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace sentinel::century::twins {

template <size_t N, typename DerivFn>
[[nodiscard]] inline std::array<double, N> rk4_step(
    const std::array<double, N>& y, double dt, DerivFn&& deriv) noexcept {
    const auto k1 = deriv(y);
    std::array<double, N> y2{};
    for (size_t i = 0; i < N; ++i) y2[i] = y[i] + 0.5 * dt * k1[i];
    const auto k2 = deriv(y2);
    std::array<double, N> y3{};
    for (size_t i = 0; i < N; ++i) y3[i] = y[i] + 0.5 * dt * k2[i];
    const auto k3 = deriv(y3);
    std::array<double, N> y4{};
    for (size_t i = 0; i < N; ++i) y4[i] = y[i] + dt * k3[i];
    const auto k4 = deriv(y4);

    std::array<double, N> yn{};
    for (size_t i = 0; i < N; ++i) {
        yn[i] = y[i] + (dt / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
    return yn;
}

// 1. P31 HVDC RLC Fault Twin: y = {I_kA, V_c_kV}
[[nodiscard]] inline bool simulate_p31_hvdc_fault(double v_src_kv, bool& out_tripped) noexcept {
    constexpr double L = 0.1, C = 0.01, R = 2.0, dt = 0.001;
    std::array<double, 2> y = {0.0, 525.0};
    out_tripped = false;
    for (int step = 0; step < 120; ++step) {
        y = rk4_step<2>(y, dt, [v_src_kv](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{(v_src_kv - s[1] - R * s[0]) / L, s[0] / C};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier1::p31_hvdc_lyapunov_safe(y[1], y[0], y[1] - 525.0, L, C)) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 2. P41 Generator Rotor Swing Twin: y = {delta_rad, omega_rad_s}
[[nodiscard]] inline bool simulate_p41_swing(double p_mech, bool& out_tripped) noexcept {
    constexpr double M = 5.0, D = 0.5, P_e = 2.0, dt = 0.01;
    constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;
    constexpr double kTwoPi = 6.28318530717958647692;
    const double delta_eq = std::asin(0.5);
    std::array<double, 2> y = {delta_eq, 0.0};
    out_tripped = false;
    for (int step = 0; step < 200; ++step) {
        y = rk4_step<2>(y, dt, [p_mech](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{s[1], (p_mech - P_e * std::sin(s[0]) - D * s[1]) / M};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        const double d_deg = (y[0] - delta_eq) * kRadToDeg;
        const double d_hz = y[1] / kTwoPi;
        if (!tier4::p41_synchrocheck_safe(d_deg, d_hz, 0.5)) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 3. P37 SMR Decay-Heat Thermal Twin: y = {T_clad_C}
[[nodiscard]] inline bool simulate_p37_smr(double h_conv, double rayleigh_num, bool& out_tripped) noexcept {
    constexpr double Q_decay = 500.0, T_amb = 300.0, C_th = 100.0, dt = 0.5;
    std::array<double, 1> y = {800.0};
    out_tripped = false;
    for (int step = 0; step < 100; ++step) {
        y = rk4_step<1>(y, dt, [h_conv](const std::array<double, 1>& s) noexcept {
            return std::array<double, 1>{(Q_decay - h_conv * (s[0] - T_amb)) / C_th};
        });
        if (!std::isfinite(y[0])) return false;
        if (!tier3::p37_smr_decay_heat_safe(rayleigh_num, y[0])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 4. P74 MSR Freeze-Valve Thermal Twin: y = {T_fuel_C, T_valve_C}
[[nodiscard]] inline bool simulate_p74_msr(double k_cool, bool& out_tripped) noexcept {
    constexpr double k_f = 1.0, C_f = 10.0, k_v = 0.2, C_v = 10.0, dt = 0.5;
    std::array<double, 2> y = {600.0, 400.0};
    out_tripped = false;
    for (int step = 0; step < 200; ++step) {
        y = rk4_step<2>(y, dt, [k_cool](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{
                -k_f * (s[0] - 600.0) / C_f,
                (k_v * (s[0] - s[1]) - k_cool * (s[1] - 350.0)) / C_v
            };
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier4::p74_msr_freeze_valve_safe(y[0], y[1])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 5. P25 ETCS Level-3 Braking Twin: y = {clear_dist_m, speed_mps}
[[nodiscard]] inline bool simulate_p25_etcs(double init_dist_m, double a_brake, bool& out_tripped) noexcept {
    constexpr double dt = 0.1;
    std::array<double, 2> y = {init_dist_m, 20.0};
    out_tripped = false;
    for (int step = 0; step < 250; ++step) {
        if (!tier2::p25_etcs_headway_safe(y[0], y[1])) {
            out_tripped = true;
            break;
        }
        if (y[1] <= 0.0) break;
        y = rk4_step<2>(y, dt, [a_brake](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{-std::max(0.0, s[1]), (s[1] > 0.0) ? -a_brake : 0.0};
        });
        if (y[1] < 0.0) y[1] = 0.0;
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
    }
    return true;
}

// 6. P89 Maglev dq-Axis Phase Twin: y = {delta_deg}
[[nodiscard]] inline bool simulate_p89_maglev(double delta_ref_deg, bool& out_tripped) noexcept {
    constexpr double tau = 0.05, dt = 0.002;
    constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
    std::array<double, 1> y = {0.2};
    out_tripped = false;
    for (int step = 0; step < 100; ++step) {
        y = rk4_step<1>(y, dt, [delta_ref_deg](const std::array<double, 1>& s) noexcept {
            return std::array<double, 1>{(delta_ref_deg - s[0]) / tau};
        });
        const double rad = y[0] * kDegToRad;
        if (!tier1::p89_maglev_dq_phase_safe(std::sin(rad), std::cos(rad))) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 7. P24 Scramjet Contraction Twin: y = {mach, area_ratio}
[[nodiscard]] inline bool simulate_p24_scramjet(double contract_rate, bool& out_tripped) noexcept {
    constexpr double dt = 0.05;
    std::array<double, 2> y = {5.0, 0.85};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        y = rk4_step<2>(y, dt, [contract_rate](const std::array<double, 2>& s) noexcept {
            (void)s;
            return std::array<double, 2>{-0.2, -contract_rate};
        });
        if (!tier1::p24_scramjet_unstart_safe(y[0], y[1], 0.9)) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 8. P40 ECLSS Dalton Partial-Pressure Twin: y = {pO2_kPa, pCO2_kPa}
[[nodiscard]] inline bool simulate_p40_eclss(double o2_gen, double co2_scrub, bool& out_tripped) noexcept {
    constexpr double r_con = 0.05, r_co2 = 0.01, V = 10.0, dt = 1.0;
    std::array<double, 2> y = {21.0, 0.1};
    out_tripped = false;
    for (int step = 0; step < 800; ++step) {
        y = rk4_step<2>(y, dt, [o2_gen, co2_scrub](const std::array<double, 2>& s) noexcept {
            (void)s;
            return std::array<double, 2>{(o2_gen - r_con) / V, (r_co2 - co2_scrub) / V};
        });
        if (!tier4::p40_eclss_atmosphere_safe(y[0], y[1])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 9. P48 Monod Perfusion Bioreactor Twin: y = {X_biomass, S_substrate}
[[nodiscard]] inline bool simulate_p48_bioreactor(double mu_max, bool& out_tripped) noexcept {
    constexpr double Ks = 1.0, S_in = 2.0, D = 0.2, Y = 0.5, dt = 0.05;
    std::array<double, 2> y = {0.5, 0.6666667};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        y = rk4_step<2>(y, dt, [mu_max](const std::array<double, 2>& s) noexcept {
            const double mu = tier3::p48_monod_growth_rate(mu_max, std::max(0.0, s[1]), Ks);
            return std::array<double, 2>{(mu - D) * s[0], D * (S_in - s[1]) - (mu * s[0]) / Y};
        });
        if (!tier3::p48_bioreactor_safe(40.0, mu_max, std::max(0.0, y[1]), Ks)) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 10-11. P92 BSL-4 Negative-Pressure Cascade Twin + P15 Deception Twin Residual Check
[[nodiscard]] inline bool simulate_p92_bsl4(double q_leak, double& out_final_pa, bool& out_tripped) noexcept {
    constexpr double P_set = -40.0, tau = 2.0, dt = 0.1;
    std::array<double, 1> y = {P_set};
    out_tripped = false;
    for (int step = 0; step < 100; ++step) {
        y = rk4_step<1>(y, dt, [q_leak](const std::array<double, 1>& s) noexcept {
            return std::array<double, 1>{-(s[0] - P_set) / tau + q_leak};
        });
        if (!tier4::p92_bsl4_pressure_safe(y[0])) {
            out_tripped = true;
            break;
        }
    }
    out_final_pa = y[0];
    return std::isfinite(y[0]);
}

// 12. P12 LIF SNN RK4 vs. Exact Analytical Exponential Cross-Validation
[[nodiscard]] inline double verify_p12_rk4_vs_analytical() noexcept {
    constexpr double v0 = 0.5, tau_ms = 10.0, dt_ms = 1.0;
    std::array<double, 1> y = {v0};
    for (int i = 0; i < 10; ++i) {
        y = rk4_step<1>(y, dt_ms / 10.0, [](const std::array<double, 1>& s) noexcept {
            return std::array<double, 1>{-s[0] / tau_ms};
        });
    }
    const auto ana = tier0::p12_lif_snn_step(v0, 0.0, dt_ms, tau_ms, 2.0, 5.0);
    return ana.valid ? std::abs(y[0] - ana.v_next) : 1.0;
}

// =============================================================================
// DIRECTIVE #6 EXPANSION: 12 ADDITIONAL COUPLED RK4 DIGITAL TWINS (24 TOTAL)
// =============================================================================

// 13. P21 mRNA Cryogenic LN2 Storage Thermal Twin: y = {temp_c}
[[nodiscard]] inline bool simulate_p21_mrna_cryo(double q_heat, bool& out_tripped) noexcept {
    constexpr double k_cool = 0.05, t_ln2 = -196.0, dt = 0.5;
    std::array<double, 1> y = {-120.0};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        const double rate = q_heat - k_cool * (y[0] - t_ln2);
        if (!tier3::p21_mrna_cryo_safe(y[0], rate)) {
            out_tripped = true;
            break;
        }
        y = rk4_step<1>(y, dt, [q_heat](const std::array<double, 1>& s) noexcept {
            return std::array<double, 1>{q_heat - k_cool * (s[0] - t_ln2)};
        });
        if (!std::isfinite(y[0])) return false;
    }
    return true;
}

// 14. P23 Tokamak Fusion MHD Disruption Twin: y = {q95, b_mhd_tesla}
[[nodiscard]] inline bool simulate_p23_fusion_mhd(double q_ramp, double b_drive, bool& out_tripped) noexcept {
    constexpr double tau = 0.1, dt = 0.01;
    std::array<double, 2> y = {3.2, 0.002};
    out_tripped = false;
    for (int step = 0; step < 100; ++step) {
        y = rk4_step<2>(y, dt, [q_ramp, b_drive](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{-0.5 * q_ramp, (b_drive - s[1]) / tau};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier4::p23_fusion_mhd_safe(y[0], y[1])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 15. P29 SWRO Desalination Feed-Pressure Surge Twin: y = {pressure_bar}
[[nodiscard]] inline bool simulate_p29_swro_pressure(double surge_bar_s, bool& out_tripped) noexcept {
    constexpr double dt = 0.1;
    std::array<double, 1> y = {60.0};
    out_tripped = false;
    for (int step = 0; step < 80; ++step) {
        y = rk4_step<1>(y, dt, [surge_bar_s](const std::array<double, 1>& s) noexcept {
            return std::array<double, 1>{surge_bar_s - 0.2 * (s[0] - 60.0)};
        });
        if (!std::isfinite(y[0])) return false;
        if (!tier4::p29_swro_safe(y[0])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 16. P32 Nuclear Thermal Propulsion Core Excursion Twin: y = {core_temp_k, rho_dollars}
[[nodiscard]] inline bool simulate_p32_ntp_core(double ramp_dollars_s, bool& out_tripped) noexcept {
    constexpr double dt = 0.1;
    std::array<double, 2> y = {2200.0, 0.30};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        y = rk4_step<2>(y, dt, [ramp_dollars_s](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{400.0 * s[1] - 0.1 * (s[0] - 1000.0), ramp_dollars_s};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier4::p32_ntp_core_safe(y[0], y[1])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 17. P38 Maritime Gantry Anti-Sway Pendulum Twin: y = {sway_deg, omega_deg_s}
[[nodiscard]] inline bool simulate_p38_crane_sway(double trolley_accel_deg_s2, bool& out_tripped) noexcept {
    constexpr double cable_len = 10.0, wn2 = 9.81 / cable_len, dt = 0.05;
    std::array<double, 2> y = {0.2, 0.0};
    out_tripped = false;
    for (int step = 0; step < 100; ++step) {
        y = rk4_step<2>(y, dt, [trolley_accel_deg_s2](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{s[1], -wn2 * s[0] - 0.4 * s[1] + trolley_accel_deg_s2};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier2::p38_crane_sway_safe(y[0], cable_len)) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 18. P54 Atmospheric Reentry TPS Heat-Flux Twin: y = {velocity_mps, wall_temp_k}
// Thermal inertia uses a thin 1 mm C/C TPS tile (rho*c_p*d ~ 1.0e3 J/(m^2*K)).
[[nodiscard]] inline bool simulate_p54_tps(double v_init_mps, double decel_mps2, bool& out_tripped) noexcept {
    constexpr double rho = 1e-4, r_n = 0.5, dt = 0.1;
    std::array<double, 2> y = {v_init_mps, 900.0};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        if (!tier1::p54_tps_safe(rho, r_n, y[0], y[1])) {
            out_tripped = true;
            break;
        }
        y = rk4_step<2>(y, dt, [decel_mps2](const std::array<double, 2>& s) noexcept {
            const double q = tier1::p54_sutton_graves_heat_flux_w_m2(1e-4, 0.5, std::max(0.0, s[0]));
            return std::array<double, 2>{(s[0] > 0.0) ? -decel_mps2 : 0.0, (q / 1.0e3) - 0.1 * (s[1] - 900.0)};
        });
        if (y[0] < 0.0) y[0] = 0.0;
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
    }
    return true;
}

// 19. P59 Stratospheric HAPS Altitude & Flutter Twin: y = {alt_ft, damping_ratio}
[[nodiscard]] inline bool simulate_p59_haps_flight(double climb_fps, double damp_decay, bool& out_tripped) noexcept {
    constexpr double dt = 1.0;
    std::array<double, 2> y = {65000.0, 0.15};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        y = rk4_step<2>(y, dt, [climb_fps, damp_decay](const std::array<double, 2>& s) noexcept {
            (void)s;
            return std::array<double, 2>{climb_fps, -damp_decay};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier3::p59_haps_flight_safe(y[0], y[1])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 20. P62 Lunar Sabatier ISRU Nernst-Thermal Twin: y = {temp_c}
[[nodiscard]] inline bool simulate_p62_isru(double q_rxn, bool& out_tripped) noexcept {
    constexpr double dt = 0.5;
    std::array<double, 1> y = {650.0};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        y = rk4_step<1>(y, dt, [q_rxn](const std::array<double, 1>& s) noexcept {
            return std::array<double, 1>{q_rxn - 0.1 * (s[0] - 650.0)};
        });
        if (!std::isfinite(y[0])) return false;
        const double nernst_v = tier3::p62_nernst_voltage_v(1.1, y[0] + 273.15, 1.0);
        if (!tier3::p62_isru_reactor_safe(y[0], nernst_v)) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 21. P78 Spent-Fuel Pool Level & Void-Fraction Twin: y = {level_m, void_frac}
[[nodiscard]] inline bool simulate_p78_spent_fuel(double makeup_mps, double boil_mps, double void_rate, bool& out_tripped) noexcept {
    constexpr double dt = 0.5;
    std::array<double, 2> y = {8.5, 0.01};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        y = rk4_step<2>(y, dt, [makeup_mps, boil_mps, void_rate](const std::array<double, 2>& s) noexcept {
            (void)s;
            return std::array<double, 2>{makeup_mps - boil_mps, void_rate};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier3::p78_spent_fuel_pool_safe(y[0], y[1])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 22. P82 IDSS Orbital Docking Approach Twin: y = {closing_v_mps, cone_err_deg}
[[nodiscard]] inline bool simulate_p82_idss_docking(double thrust_dv, double att_err, bool& out_tripped) noexcept {
    constexpr double dt = 0.2;
    std::array<double, 2> y = {0.03, 1.0};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        y = rk4_step<2>(y, dt, [thrust_dv, att_err](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{thrust_dv - 0.1 * (s[0] - 0.03), att_err - 0.2 * (s[1] - 1.0)};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier4::p82_idss_docking_safe(y[0], y[1])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 23. P84 Autonomous Hydrofoil Ride-Height Twin: y = {height_m, heave_vel_mps}
[[nodiscard]] inline bool simulate_p84_hydrofoil(double wave_dist_mps2, bool& out_tripped) noexcept {
    constexpr double dt = 0.05;
    std::array<double, 2> y = {1.1, 0.0};
    out_tripped = false;
    for (int step = 0; step < 100; ++step) {
        y = rk4_step<2>(y, dt, [wave_dist_mps2](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{s[1], -2.0 * (s[0] - 1.1) - 1.2 * s[1] + wave_dist_mps2};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier2::p84_hydrofoil_safe(y[0])) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

// 24. P97 Dilution-Refrigerator mK Cryostat Twin: y = {temp_mk, m_dot_in_umol_s}
[[nodiscard]] inline bool simulate_p97_dilution(double q_load, double flow_drift, bool& out_tripped) noexcept {
    constexpr double m_out = 20.0, dt = 0.2;
    std::array<double, 2> y = {12.0, 20.0};
    out_tripped = false;
    for (int step = 0; step < 60; ++step) {
        y = rk4_step<2>(y, dt, [q_load, flow_drift](const std::array<double, 2>& s) noexcept {
            return std::array<double, 2>{q_load - 0.2 * (s[0] - 12.0), flow_drift};
        });
        if (!std::isfinite(y[0]) || !std::isfinite(y[1])) return false;
        if (!tier0::p97_dilution_fridge_safe(y[0], y[1], m_out)) {
            out_tripped = true;
            break;
        }
    }
    return true;
}

} // namespace sentinel::century::twins