#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <span>
#include <sstream>
#include <string>

namespace sentinel::century::tier2 {

// P06: Confidential Computing Enclave Isolation (TDX / SEV-SNP verification + zeroize)
[[nodiscard]] inline bool p06_enclave_attested(bool hw_mem_encrypted, bool pcr_golden_match, bool debug_disabled) noexcept {
    return hw_mem_encrypted && pcr_golden_match && debug_disabled;
}
inline void p06_zeroize_enclave_buffer(std::span<uint8_t> secret) noexcept {
    if (!secret.empty()) {
        OPENSSL_cleanse(secret.data(), secret.size());
    }
}

// P07: Zero-Knowledge-Style Salted Hash-Commitment SLA Attestation Envelope (zk-SLA)
// Note: Commits to predicate (h(x) >= 0 && latency_ns < max_ns) without disclosing raw values.
struct ZkSlaCommitment {
    bool        sla_satisfied{false};
    std::string commitment_hex;
};
[[nodiscard]] inline ZkSlaCommitment p07_commit_sla_attestation(
    double barrier_h, double latency_ns, const std::string& salt_hex, double max_latency_ns = 120.0) {
    ZkSlaCommitment out{};
    out.sla_satisfied = std::isfinite(barrier_h) && std::isfinite(latency_ns) && std::isfinite(max_latency_ns) &&
                        max_latency_ns > 0.0 && barrier_h >= 0.0 && latency_ns >= 0.0 && latency_ns < max_latency_ns;

    std::ostringstream stmt;
    stmt << "ZKSLA-V1|" << (out.sla_satisfied ? "PASS" : "FAIL")
         << "|h=" << std::fixed << std::setprecision(6) << barrier_h
         << "|lat=" << latency_ns << "|salt=" << salt_hex;
    const std::string data = stmt.str();

    unsigned char digest[EVP_MAX_MD_SIZE]{};
    unsigned int dlen = 0;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) return out;
    const bool ok =
        (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1) &&
        (EVP_DigestUpdate(ctx, data.data(), data.size()) == 1) &&
        (EVP_DigestFinal_ex(ctx, digest, &dlen) == 1);
    EVP_MD_CTX_free(ctx);

    if (ok) {
        std::ostringstream hex;
        for (unsigned int i = 0; i < dlen; ++i) {
            hex << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(digest[i]);
        }
        out.commitment_hex = hex.str();
    }
    return out;
}

// P25: High-Speed Rail Autonomous ETCS Level 3 / CBTC Signaling Guard (SIL-4 braking headway)
[[nodiscard]] inline double p25_etcs_braking_distance_m(
    double speed_mps, double react_s, double decel_mps2, double margin_m) noexcept {
    if (!std::isfinite(speed_mps) || !std::isfinite(react_s) || !std::isfinite(decel_mps2) ||
        !std::isfinite(margin_m) || speed_mps < 0.0 || react_s < 0.0 || decel_mps2 <= 0.0 || margin_m < 0.0) {
        return 1e30;
    }
    const double d = (speed_mps * react_s) + ((speed_mps * speed_mps) / (2.0 * decel_mps2)) + margin_m;
    return std::isfinite(d) ? d : 1e30;
}
[[nodiscard]] inline bool p25_etcs_headway_safe(
    double clear_dist_m, double speed_mps, double react_s = 1.0, double decel_mps2 = 1.0, double margin_m = 50.0) noexcept {
    return std::isfinite(clear_dist_m) && clear_dist_m >= p25_etcs_braking_distance_m(speed_mps, react_s, decel_mps2, margin_m);
}

// P38: Autonomous Container Port STS Crane Anti-Sway Gate (Variable-L pendulum, |theta| <= 1.5 deg)
[[nodiscard]] inline double p38_pendulum_omega(double cable_length_m, double g = 9.81) noexcept {
    if (!std::isfinite(cable_length_m) || cable_length_m <= 0.0 || !std::isfinite(g) || g <= 0.0) return 0.0;
    const double w = std::sqrt(g / cable_length_m);
    return std::isfinite(w) ? w : 0.0;
}
[[nodiscard]] inline bool p38_crane_sway_safe(double sway_deg, double cable_length_m, double max_sway_deg = 1.5) noexcept {
    return std::isfinite(sway_deg) && std::isfinite(max_sway_deg) && max_sway_deg >= 0.0 &&
           p38_pendulum_omega(cable_length_m) > 0.0 &&
           std::abs(sway_deg) <= max_sway_deg;
}

// P45: Sovereign Anti-Subpoena Data-Sharding Vault (Exact Shamir (k,n) over GF(2^8), poly 0x11B)
class ShamirGf256 {
public:
    static constexpr size_t MAX_SHARES = 16;

    static constexpr uint8_t gf_mul(uint8_t a, uint8_t b) noexcept {
        uint8_t p = 0;
        for (int i = 0; i < 8; ++i) {
            if (b & 1U) p ^= a;
            const bool hi = (a & 0x80U) != 0U;
            a = static_cast<uint8_t>(a << 1U);
            if (hi) a ^= 0x1BU;
            b = static_cast<uint8_t>(b >> 1U);
        }
        return p;
    }

    static constexpr uint8_t gf_pow(uint8_t base, uint8_t exp) noexcept {
        uint8_t res = 1;
        while (exp > 0) {
            if (exp & 1U) res = gf_mul(res, base);
            base = gf_mul(base, base);
            exp = static_cast<uint8_t>(exp >> 1U);
        }
        return res;
    }

    static constexpr uint8_t gf_inv(uint8_t a) noexcept {
        return (a == 0U) ? 0U : gf_pow(a, 254U);
    }

    // Evaluates degree-(k-1) polynomial at x = 1..n (zero heap allocation)
    static bool split_byte(
        uint8_t secret, uint8_t k, uint8_t n, uint64_t seed,
        std::array<uint8_t, MAX_SHARES>& out_x,
        std::array<uint8_t, MAX_SHARES>& out_y) noexcept {
        if (k == 0 || k > n || n > MAX_SHARES) return false;

        std::array<uint8_t, MAX_SHARES> coeffs{};
        coeffs[0] = secret;
        uint64_t s = seed;
        for (uint8_t i = 1; i < k; ++i) {
            s += 0x9E3779B97F4A7C15ULL;
            uint64_t z = s;
            z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
            z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
            coeffs[i] = static_cast<uint8_t>((z ^ (z >> 31U)) & 0xFFU);
        }

        for (uint8_t idx = 0; idx < n; ++idx) {
            const uint8_t x = static_cast<uint8_t>(idx + 1U);
            uint8_t y = 0;
            uint8_t x_pow = 1;
            for (uint8_t j = 0; j < k; ++j) {
                y ^= gf_mul(coeffs[j], x_pow);
                x_pow = gf_mul(x_pow, x);
            }
            out_x[idx] = x;
            out_y[idx] = y;
        }
        return true;
    }

    // Exact Lagrange interpolation at x = 0 over GF(2^8)
    static bool reconstruct_byte(
        std::span<const uint8_t> xs,
        std::span<const uint8_t> ys,
        uint8_t& out_secret) noexcept {
        const size_t k = xs.size();
        if (k == 0 || ys.size() != k || k > MAX_SHARES) return false;

        uint8_t secret = 0;
        for (size_t i = 0; i < k; ++i) {
            uint8_t num = 1;
            uint8_t den = 1;
            for (size_t j = 0; j < k; ++j) {
                if (i == j) continue;
                const uint8_t diff = static_cast<uint8_t>(xs[j] ^ xs[i]);
                if (diff == 0U) return false; // Duplicate x coordinate
                num = gf_mul(num, xs[j]);
                den = gf_mul(den, diff);
            }
            const uint8_t basis = gf_mul(num, gf_inv(den));
            secret ^= gf_mul(ys[i], basis);
        }
        out_secret = secret;
        return true;
    }
};

// P47: Low-Pressure Hyperloop Pneumatic Aerodynamics Sentry (Kantrowitz limit @ ~100 Pa)
[[nodiscard]] inline bool p47_hyperloop_safe(
    double tube_pressure_pa, double pod_mach, double kantrowitz_mach = 0.72, double max_pressure_pa = 500.0) noexcept {
    return std::isfinite(tube_pressure_pa) && std::isfinite(pod_mach) &&
           std::isfinite(kantrowitz_mach) && std::isfinite(max_pressure_pa) &&
           kantrowitz_mach > 0.0 && max_pressure_pa >= 0.0 &&
           tube_pressure_pa >= 0.0 && tube_pressure_pa <= max_pressure_pa &&
           pod_mach >= 0.0 && pod_mach < kantrowitz_mach;
}

// P58: Nuclear Arctic Icebreaker Hydrodynamics Sentry (Transverse GM & hull strain)
[[nodiscard]] inline bool p58_icebreaker_safe(
    double metacentric_height_m, double hull_microstrain, double min_gm_m = 0.5, double max_microstrain = 1200.0) noexcept {
    return std::isfinite(metacentric_height_m) && std::isfinite(hull_microstrain) &&
           std::isfinite(min_gm_m) && std::isfinite(max_microstrain) && max_microstrain >= 0.0 &&
           metacentric_height_m >= min_gm_m && std::abs(hull_microstrain) <= max_microstrain;
}

// P84: Electric Marine Hydrofoil Active Flap Sentry (ride-height CBF @ 30 knots)
[[nodiscard]] inline bool p84_hydrofoil_safe(
    double ride_height_m, double min_h_m = 0.4, double max_h_m = 1.8) noexcept {
    return std::isfinite(ride_height_m) && std::isfinite(min_h_m) && std::isfinite(max_h_m) &&
           min_h_m <= max_h_m && ride_height_m >= min_h_m && ride_height_m <= max_h_m;
}

// P85: Tunnel Boring Machine (TBM) Earth Pressure Balance Sentry (Exact Rankine Ka/Kp bounds)
[[nodiscard]] inline bool p85_tbm_rankine_safe(
    double chamber_kpa, double soil_unit_wt_kn_m3, double depth_m, double friction_angle_deg) noexcept {
    constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
    if (!std::isfinite(chamber_kpa) || !std::isfinite(soil_unit_wt_kn_m3) ||
        !std::isfinite(depth_m) || !std::isfinite(friction_angle_deg) ||
        soil_unit_wt_kn_m3 <= 0.0 || depth_m <= 0.0 || friction_angle_deg <= 0.0 || friction_angle_deg >= 60.0) {
        return false;
    }
    const double t = std::tan((45.0 - 0.5 * friction_angle_deg) * kDegToRad);
    const double ka = t * t;
    if (!std::isfinite(ka) || ka <= 0.0) return false;
    const double kp = 1.0 / ka;
    const double sigma_v = soil_unit_wt_kn_m3 * depth_m;
    return std::isfinite(kp) && std::isfinite(sigma_v) &&
           chamber_kpa >= (ka * sigma_v) && chamber_kpa <= (kp * sigma_v);
}

// P86: Automated Straddle Carrier Container Collision Sentry (3D clearance CBF)
[[nodiscard]] inline bool p86_straddle_carrier_safe(
    double min_obstacle_clearance_m, double safe_margin_m = 1.0) noexcept {
    return std::isfinite(min_obstacle_clearance_m) && std::isfinite(safe_margin_m) &&
           safe_margin_m >= 0.0 && min_obstacle_clearance_m >= safe_margin_m;
}

// P87: Freight Train ECP Brake Sentry (1D 3 km pipe propagation uniformity)
[[nodiscard]] inline bool p87_ecp_brake_safe(
    double p_head_psi, double p_tail_psi, double max_delta_psi = 10.0, double min_line_psi = 60.0) noexcept {
    return std::isfinite(p_head_psi) && std::isfinite(p_tail_psi) &&
           std::isfinite(max_delta_psi) && std::isfinite(min_line_psi) &&
           max_delta_psi >= 0.0 && min_line_psi >= 0.0 &&
           p_head_psi >= min_line_psi && p_tail_psi >= min_line_psi &&
           std::abs(p_head_psi - p_tail_psi) <= max_delta_psi;
}

// P95: Semiconductor CMP Planarization Gate (Exact Preston MRR = k_P * P * V)
[[nodiscard]] inline double p95_preston_mrr(double k_preston, double pressure_pa, double rel_vel_mps) noexcept {
    if (!std::isfinite(k_preston) || !std::isfinite(pressure_pa) || !std::isfinite(rel_vel_mps) ||
        k_preston < 0.0 || pressure_pa < 0.0 || rel_vel_mps < 0.0) {
        return -1.0;
    }
    const double mrr = k_preston * pressure_pa * rel_vel_mps;
    return std::isfinite(mrr) ? mrr : -1.0;
}
[[nodiscard]] inline bool p95_cmp_safe(
    double thickness_nm, double min_endpoint_nm, double k_preston, double pressure_pa, double rel_vel_mps,
    double max_mrr) noexcept {
    const double mrr = p95_preston_mrr(k_preston, pressure_pa, rel_vel_mps);
    return std::isfinite(thickness_nm) && std::isfinite(min_endpoint_nm) && std::isfinite(max_mrr) &&
           max_mrr >= 0.0 && thickness_nm >= min_endpoint_nm && mrr >= 0.0 && mrr <= max_mrr;
}

// P96: Atomic Layer Deposition (ALD) Fast-Pulsed Precursor Sentry (non-overlap dt >= 50 ms)
[[nodiscard]] inline bool p96_ald_nonoverlap_safe(double purge_gap_ms, double min_gap_ms = 50.0) noexcept {
    return std::isfinite(purge_gap_ms) && std::isfinite(min_gap_ms) &&
           min_gap_ms >= 0.0 && purge_gap_ms >= min_gap_ms;
}

// P100: Unified Neuro-Symbolic Cognitive Safety & Constitutional Guard
[[nodiscard]] inline bool p100_constitutional_guard_pass(
    bool formal_invariants_hold, bool tpm_dual_custody_ok, bool kill_switch_clear) noexcept {
    return formal_invariants_hold && tpm_dual_custody_ok && kill_switch_clear;
}

} // namespace sentinel::century::tier2
