#pragma once

#include "century/frontier_f1_f14.hpp"
#include "century/tier0_extreme_physics.hpp"
#include "century/tier1_kernel_propulsion.hpp"
#include "century/tier2_trust_transit_fab.hpp"
#include "century/tier3_formal_planetary_bio.hpp"
#include "century/tier4_planetary_infra.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace sentinel::century::dispatch {

inline constexpr uint32_t kCartMagic   = 0x54524143U; // "CART" LE
inline constexpr size_t   kHeaderBytes = 12U;
inline constexpr size_t   kMaxParams   = 8U;

enum class DecodeStatus : uint8_t {
    NOT_MY_PROTOCOL = 0,
    VALID           = 1,
    MALFORMED       = 2
};

struct DecodedFrame {
    uint16_t pillar_id{0};
    uint16_t flags{0};
    uint32_t param_count{0};
    double   params[kMaxParams]{};
};

[[nodiscard]] inline uint16_t read_u16_le(const uint8_t* p) noexcept {
    return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8U));
}

[[nodiscard]] inline uint32_t read_u32_le(const uint8_t* p) noexcept {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8U) |
           (static_cast<uint32_t>(p[2]) << 16U) |
           (static_cast<uint32_t>(p[3]) << 24U);
}

[[nodiscard]] inline double read_f64_le(const uint8_t* p) noexcept {
    double v = 0.0;
    std::memcpy(&v, p, sizeof(double));
    return v;
}

[[nodiscard]] inline bool is_cart_frame(const uint8_t* data, size_t len) noexcept {
    return (data != nullptr) && (len >= 4U) && (read_u32_le(data) == kCartMagic);
}

[[nodiscard]] inline DecodeStatus decode_cart_frame(const uint8_t* data, size_t len, DecodedFrame& out) noexcept {
    if (!is_cart_frame(data, len)) return DecodeStatus::NOT_MY_PROTOCOL;
    if (len < kHeaderBytes) return DecodeStatus::MALFORMED;

    out.pillar_id   = read_u16_le(data + 4U);
    out.flags       = read_u16_le(data + 6U);
    out.param_count = read_u32_le(data + 8U);

    if (out.pillar_id == 0U || out.pillar_id > 100U || out.param_count > kMaxParams) {
        return DecodeStatus::MALFORMED;
    }
    const size_t needed = kHeaderBytes + static_cast<size_t>(out.param_count) * sizeof(double);
    if (len < needed) return DecodeStatus::MALFORMED;

    for (uint32_t i = 0; i < out.param_count; ++i) {
        out.params[i] = read_f64_le(data + kHeaderBytes + static_cast<size_t>(i) * sizeof(double));
    }
    return DecodeStatus::VALID;
}

[[nodiscard]] inline bool to_bool(double d) noexcept { return std::isfinite(d) && d >= 0.5; }
[[nodiscard]] inline bool to_u32(double d, uint32_t& out) noexcept {
    if (!std::isfinite(d) || d < 0.0 || d > 4294967295.0) return false;
    out = static_cast<uint32_t>(d);
    return true;
}
[[nodiscard]] inline bool to_u64(double d, uint64_t& out) noexcept {
    if (!std::isfinite(d) || d < 0.0 || d > 9.0e15) return false;
    out = static_cast<uint64_t>(d);
    return true;
}

// 1. ics-guard (17 wire-dispatched + P02 native cbf_certificate.hpp = 18 Pillars)
[[nodiscard]] inline bool dispatch_ics_pillars(const DecodedFrame& f, bool& out_safe) noexcept {
    out_safe = false;
    switch (f.pillar_id) {
        case 23: if (f.param_count >= 2U) out_safe = tier4::p23_fusion_mhd_safe(f.params[0], f.params[1]); return true;
        case 26: if (f.param_count >= 5U) out_safe = tier3::p26_egs_seismicity_safe(f.params[0], f.params[1], f.params[2], f.params[3], f.params[4]); return true;
        case 29: if (f.param_count >= 1U) out_safe = tier4::p29_swro_safe(f.params[0]); return true;
        case 31: if (f.param_count >= 5U) out_safe = tier1::p31_hvdc_lyapunov_safe(f.params[0], f.params[1], f.params[2], f.params[3], f.params[4]); return true;
        case 37: if (f.param_count >= 2U) out_safe = tier3::p37_smr_decay_heat_safe(f.params[0], f.params[1]); return true;
        case 41: if (f.param_count >= 3U) out_safe = tier4::p41_synchrocheck_safe(f.params[0], f.params[1], f.params[2]); return true;
        case 52: if (f.param_count >= 2U) out_safe = tier3::p52_lunar_fission_safe(f.params[0], f.params[1]); return true;
        case 53: if (f.param_count >= 3U) out_safe = tier1::p53_uhv_gis_safe(f.params[0], f.params[1], f.params[2]); return true;
        case 60: if (f.param_count >= 3U) out_safe = tier1::p60_sco2_brayton_safe(f.params[0], f.params[1], f.params[2]); return true;
        case 67: if (f.param_count >= 1U) out_safe = tier1::p67_smes_quench_safe(f.params[0]); return true;
        case 74: if (f.param_count >= 2U) out_safe = tier4::p74_msr_freeze_valve_safe(f.params[0], f.params[1]); return true;
        case 75: if (f.param_count >= 2U) out_safe = tier1::p75_spallation_target_safe(f.params[0], f.params[1]); return true;
        case 76: if (f.param_count >= 3U) out_safe = tier1::p76_icf_symmetry_safe(f.params[0], f.params[1], f.params[2]); return true;
        case 77: if (f.param_count >= 2U) out_safe = tier1::p77_srf_cavity_safe(f.params[0], f.params[1]); return true;
        case 78: if (f.param_count >= 2U) out_safe = tier3::p78_spent_fuel_pool_safe(f.params[0], f.params[1]); return true;
        case 91: if (f.param_count >= 2U) out_safe = tier4::p91_dac_calciner_safe(f.params[0], f.params[1]); return true;
        case 93: if (f.param_count >= 2U) out_safe = tier4::p93_uv_aop_safe(f.params[0], f.params[1]); return true;
        default: return false;
    }
}

// 2. ccsds-guard (26 Pillars)
[[nodiscard]] inline bool dispatch_aerospace_pillars(const DecodedFrame& f, bool& out_safe) noexcept {
    out_safe = false;
    switch (f.pillar_id) {
        case 13: { uint32_t n = 0, flt = 0, ack = 0; if (f.param_count >= 3U && to_u32(f.params[0], n) && to_u32(f.params[1], flt) && to_u32(f.params[2], ack)) out_safe = tier4::p13_abft_quorum_safe(n, flt, ack); return true; }
        case 19: if (f.param_count >= 1U) out_safe = tier4::p19_lasercom_pointing_safe(f.params[0]); return true;
        case 20: if (f.param_count >= 2U) out_safe = tier4::p20_evtol_envelope_safe(f.params[0], f.params[1]); return true;
        case 22: if (f.param_count >= 3U) out_safe = tier1::p22_dew_optic_safe(f.params[0], f.params[1], f.params[2]); return true;
        case 24: if (f.param_count >= 3U) out_safe = tier1::p24_scramjet_unstart_safe(f.params[0], f.params[1], f.params[2]); return true;
        case 28: if (f.param_count >= 2U) out_safe = tier3::p28_cdm_conjunction_safe(f.params[0], f.params[1]); return true;
        case 30: if (f.param_count >= 2U) out_safe = tier4::p30_sbsp_beam_safe(f.params[0], f.params[1]); return true;
        case 32: if (f.param_count >= 2U) out_safe = tier4::p32_ntp_core_safe(f.params[0], f.params[1]); return true;
        case 35: if (f.param_count >= 2U) out_safe = tier3::p35_planetary_defense_safe(f.params[0], f.params[1]); return true;
        case 40: if (f.param_count >= 2U) out_safe = tier4::p40_eclss_atmosphere_safe(f.params[0], f.params[1]); return true;
        case 42: if (f.param_count >= 2U) out_safe = tier0::p42_quantum_nav_safe(f.params[0], f.params[1]); return true;
        case 44: if (f.param_count >= 2U) out_safe = tier3::p44_lander_descent_safe(f.params[0], f.params[1]); return true;
        case 49: if (f.param_count >= 3U) out_safe = tier4::p49_space_bgp_los_safe(f.params[0], f.params[1], to_bool(f.params[2])); return true;
        case 54: if (f.param_count >= 4U) out_safe = tier1::p54_tps_safe(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 56: if (f.param_count >= 5U) out_safe = tier1::p56_cryo_aviation_safe(f.params[0], f.params[1], f.params[2], f.params[3], f.params[4]); return true;
        case 59: if (f.param_count >= 2U) out_safe = tier3::p59_haps_flight_safe(f.params[0], f.params[1]); return true;
        case 62: if (f.param_count >= 2U) out_safe = tier3::p62_isru_reactor_safe(f.params[0], f.params[1]); return true;
        case 63: if (f.param_count >= 1U) out_safe = tier3::p63_mirror_cophasing_safe(f.params[0]); return true;
        case 66: if (f.param_count >= 4U) out_safe = tier0::p66_cold_atom_gravimeter_safe(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 68: if (f.param_count >= 7U) out_safe = tier1::p68_dircm_nfz_safe({f.params[0], f.params[1], f.params[2]}, {f.params[3], f.params[4], f.params[5]}, f.params[6]); return true;
        case 72: if (f.param_count >= 4U) out_safe = tier0::p72_thz_ndt_safe(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 79: if (f.param_count >= 2U) out_safe = tier4::p79_halo_orbit_safe(f.params[0], f.params[1]); return true;
        case 80: if (f.param_count >= 2U) out_safe = tier4::p80_space_tether_safe(f.params[0], f.params[1]); return true;
        case 81: if (f.param_count >= 4U) out_safe = tier4::p81_aerocapture_safe(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 82: if (f.param_count >= 2U) out_safe = tier4::p82_idss_docking_safe(f.params[0], f.params[1]); return true;
        case 83: if (f.param_count >= 2U) out_safe = tier4::p83_hall_thruster_safe(f.params[0], f.params[1]); return true;
        default: return false;
    }
}

// 3. net-guard (14 Pillars)
[[nodiscard]] inline bool dispatch_net_pillars(const DecodedFrame& f, bool& out_safe) noexcept {
    out_safe = false;
    switch (f.pillar_id) {
        case 10: { uint32_t pool = 0; if (f.param_count >= 3U && to_u32(f.params[2], pool)) out_safe = tier0::p10_qkd014_link_safe(f.params[0], f.params[1], pool); return true; }
        case 12: if (f.param_count >= 6U) out_safe = tier0::p12_lif_snn_step(f.params[0], f.params[1], f.params[2], f.params[3], f.params[4], f.params[5]).valid; return true;
        case 27: if (f.param_count >= 4U) out_safe = tier0::p27_qubit_pulse_safe(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 39: if (f.param_count >= 2U) out_safe = tier0::p39_optical_clock_safe(f.params[0], f.params[1]); return true;
        case 43: if (f.param_count >= 2U) out_safe = tier1::p43_synchrotron_beam_safe(f.params[0], f.params[1]); return true;
        case 51: if (f.param_count >= 2U) out_safe = tier0::p51_noble_tpc_safe(f.params[0], f.params[1]); return true;
        case 57: if (f.param_count >= 2U) out_safe = tier0::p57_gravwave_lock_safe(f.params[0], f.params[1]); return true;
        case 61: if (f.param_count >= 4U) out_safe = tier0::p61_bell_entanglement_valid(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 69: if (f.param_count >= 4U) out_safe = tier0::p69_pic_waveguide_safe(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 70: { uint32_t ones = 0, total = 0; if (f.param_count >= 2U && to_u32(f.params[0], ones) && to_u32(f.params[1], total) && total >= 1U && total <= 64U && ones <= total) { std::array<uint8_t, 64> bits{}; for (uint32_t i = 0; i < ones; ++i) bits[i] = 1U; out_safe = tier0::p70_qrng_entropy_healthy(std::span<const uint8_t>(bits.data(), total)); } return true; }
        case 71: if (f.param_count >= 3U) out_safe = tier0::p71_rydberg_rf_safe(f.params[0], f.params[1], f.params[2]); return true;
        case 73: if (f.param_count >= 2U) out_safe = tier0::p73_fso_turbulence_safe(f.params[0], f.params[1]); return true;
        case 97: if (f.param_count >= 3U) out_safe = tier0::p97_dilution_fridge_safe(f.params[0], f.params[1], f.params[2]); return true;
        case 99: if (f.param_count >= 1U) out_safe = tier1::p99_wakefield_safe(f.params[0]); return true;
        default: return false;
    }
}

// 4. motion-guard (14 Pillars)
[[nodiscard]] inline bool dispatch_motion_pillars(const DecodedFrame& f, bool& out_safe) noexcept {
    out_safe = false;
    switch (f.pillar_id) {
        case 14: if (f.param_count >= 1U) out_safe = tier4::p14_subsea_cable_safe(f.params[0]); return true;
        case 25: if (f.param_count >= 2U) out_safe = tier2::p25_etcs_headway_safe(f.params[0], f.params[1]); return true;
        case 33: if (f.param_count >= 2U) out_safe = tier3::p33_abyssal_riser_safe(f.params[0], f.params[1]); return true;
        case 38: if (f.param_count >= 2U) out_safe = tier2::p38_crane_sway_safe(f.params[0], f.params[1]); return true;
        case 46: if (f.param_count >= 2U) out_safe = tier4::p46_telesurgical_tdpa_safe(f.params[0], f.params[1]); return true;
        case 47: if (f.param_count >= 2U) out_safe = tier2::p47_hyperloop_safe(f.params[0], f.params[1]); return true;
        case 58: if (f.param_count >= 2U) out_safe = tier2::p58_icebreaker_safe(f.params[0], f.params[1]); return true;
        case 65: if (f.param_count >= 5U) out_safe = tier1::p65_submarine_quieting_safe(f.params[0], f.params[1], f.params[2], f.params[3], f.params[4]); return true;
        case 84: if (f.param_count >= 1U) out_safe = tier2::p84_hydrofoil_safe(f.params[0]); return true;
        case 85: if (f.param_count >= 4U) out_safe = tier2::p85_tbm_rankine_safe(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 86: if (f.param_count >= 1U) out_safe = tier2::p86_straddle_carrier_safe(f.params[0]); return true;
        case 87: if (f.param_count >= 2U) out_safe = tier2::p87_ecp_brake_safe(f.params[0], f.params[1]); return true;
        case 88: if (f.param_count >= 1U) out_safe = tier4::p88_vent_sampler_safe(f.params[0]); return true;
        case 89: if (f.param_count >= 2U) out_safe = tier1::p89_maglev_dq_phase_safe(f.params[0], f.params[1]); return true;
        default: return false;
    }
}

// 5. vision-guard (14 Pillars)
[[nodiscard]] inline bool dispatch_vision_pillars(const DecodedFrame& f, bool& out_safe) noexcept {
    out_safe = false;
    switch (f.pillar_id) {
        case 17: if (f.param_count >= 1U) out_safe = tier4::p17_euv_lithography_safe(f.params[0]); return true;
        case 18: { uint64_t cand = 0, ref = 0; uint32_t kl = 0; if (f.param_count >= 3U && to_u64(f.params[0], cand) && to_u64(f.params[1], ref) && to_u32(f.params[2], kl)) { const std::array<uint64_t, 1> r = {ref}; out_safe = tier0::p18_dna_synthesis_allowed(cand, std::span<const uint64_t>(r), kl); } return true; }
        case 21: if (f.param_count >= 2U) out_safe = tier3::p21_mrna_cryo_safe(f.params[0], f.params[1]); return true;
        case 34: if (f.param_count >= 4U) out_safe = tier0::p34_biometric_egate_pass(to_bool(f.params[0]), to_bool(f.params[1]), f.params[2], f.params[3]); return true;
        case 36: if (f.param_count >= 2U) out_safe = tier0::p36_bci_shannon_safe(f.params[0], f.params[1]); return true;
        case 48: if (f.param_count >= 4U) out_safe = tier3::p48_bioreactor_safe(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 55: if (f.param_count >= 4U) out_safe = tier3::p55_saf_biorefinery_safe(f.params[0], f.params[1], f.params[2], f.params[3]); return true;
        case 64: if (f.param_count >= 2U) out_safe = tier3::p64_lyophilization_safe(f.params[0], f.params[1]); return true;
        case 90: if (f.param_count >= 1U) out_safe = tier4::p90_nanofiltration_safe(f.params[0]); return true;
        case 92: if (f.param_count >= 1U) out_safe = tier4::p92_bsl4_pressure_safe(f.params[0]); return true;
        case 94: if (f.param_count >= 2U) out_safe = tier3::p94_incubator_safe(f.params[0], f.params[1]); return true;
        case 95: if (f.param_count >= 6U) out_safe = tier2::p95_cmp_safe(f.params[0], f.params[1], f.params[2], f.params[3], f.params[4], f.params[5]); return true;
        case 96: if (f.param_count >= 1U) out_safe = tier2::p96_ald_nonoverlap_safe(f.params[0]); return true;
        case 98: if (f.param_count >= 3U) out_safe = tier1::p98_exascale_cooling_safe(f.params[0], f.params[1], f.params[2]); return true;
        default: return false;
    }
}

// Core Platform Hosts (10 wire-dispatched + P01, P03, P04, P45 native = 14 Pillars)
[[nodiscard]] inline bool dispatch_core_pillars(const DecodedFrame& f, bool& out_safe) noexcept {
    out_safe = false;
    switch (f.pillar_id) {
        case 5:   { uint32_t nics = 0, rel = 0, ram = 0; if (f.param_count >= 5U && to_u32(f.params[1], nics) && to_u32(f.params[2], rel) && to_u32(f.params[4], ram)) out_safe = tier0::p05_ipc1000_compliant({to_bool(f.params[0]), nics, rel, f.params[3], ram}); return true; }
        case 6:   if (f.param_count >= 3U) out_safe = tier2::p06_enclave_attested(to_bool(f.params[0]), to_bool(f.params[1]), to_bool(f.params[2])); return true;
        case 7:   if (f.param_count >= 2U) out_safe = std::isfinite(f.params[0]) && std::isfinite(f.params[1]) && f.params[0] >= 0.0 && f.params[1] >= 0.0 && f.params[1] < 120.0; return true;
        case 8:   if (f.param_count >= 2U) out_safe = tier0::p08_tempest_emsec_safe(f.params[0], f.params[1]); return true;
        case 9:   { uint32_t cr = 0; if (f.param_count >= 3U && to_u32(f.params[1], cr)) out_safe = tier3::p09_fuzz_campaign_bounded(f.params[0], cr, to_bool(f.params[2])); return true; }
        case 11:  { uint32_t og = 0, ng = 0; uint64_t dr = 0; if (f.param_count >= 4U && to_u32(f.params[0], og) && to_u32(f.params[1], ng) && to_u64(f.params[3], dr)) out_safe = tier1::p11_ebpf_livepatch_safe(og, ng, f.params[2], dr); return true; }
        case 15:  if (f.param_count >= 2U) out_safe = tier3::p15_deception_twin_consistent(f.params[0], f.params[1]); return true;
        case 16:  if (f.param_count >= 4U && std::isfinite(f.params[3])) { const auto q = tier4::p16_compute_actuarial_risk(f.params[0], f.params[1], f.params[2]); out_safe = q.valid && q.pml_usd <= f.params[3]; } return true;
        case 50:  if (f.param_count >= 5U) { const std::array<float, 4> w = {static_cast<float>(f.params[0]), static_cast<float>(f.params[1]), static_cast<float>(f.params[2]), static_cast<float>(f.params[3])}; out_safe = tier3::p50_model_weight_safe(w, 2U, 2U, f.params[4]); } return true;
        case 100: if (f.param_count >= 3U) out_safe = tier2::p100_constitutional_guard_pass(to_bool(f.params[0]), to_bool(f.params[1]), to_bool(f.params[2])); return true;
        default:  return false;
    }
}

} // namespace sentinel::century::dispatch