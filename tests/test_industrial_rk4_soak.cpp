#include "century/century.hpp"
#include "century/industrial_rk4_twins.hpp"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <new>

namespace {
std::atomic<bool>     g_track_allocs{false};
std::atomic<uint64_t> g_alloc_count{0};
} // namespace

void* operator new(std::size_t sz) {
    if (g_track_allocs.load(std::memory_order_relaxed)) {
        g_alloc_count.fetch_add(1ULL, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz == 0 ? 1 : sz);
    if (!p) throw std::bad_alloc{};
    return p;
}
void* operator new[](std::size_t sz) {
    if (g_track_allocs.load(std::memory_order_relaxed)) {
        g_alloc_count.fetch_add(1ULL, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz == 0 ? 1 : sz);
    if (!p) throw std::bad_alloc{};
    return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

#define REQUIRE(cond)                                                            \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "[FAIL] Line " << __LINE__ << ": " #cond << std::endl;  \
            return 1;                                                            \
        }                                                                        \
    } while (0)

namespace {
namespace cd = sentinel::century::dispatch;
namespace tw = sentinel::century::twins;

struct SoakCase {
    uint8_t          owner;
    cd::DecodedFrame frame;
};

const std::array<SoakCase, 95> kSoakCases = {{
    {0, {  5, 0, 5, {1.0, 2.0, 2.0, 25.0, 32.0, 0, 0, 0}}},
    {0, {  6, 0, 3, {1.0, 1.0, 1.0, 0, 0, 0, 0, 0}}},
    {0, {  7, 0, 2, {0.5, 20.0, 0, 0, 0, 0, 0, 0}}},
    {0, {  8, 0, 2, {4.0, 0.05, 0, 0, 0, 0, 0, 0}}},
    {0, {  9, 0, 3, {1.0, 0.0, 1.0, 0, 0, 0, 0, 0}}},
    {0, { 11, 0, 4, {1.0, 2.0, 0.5, 0.0, 0, 0, 0, 0}}},
    {0, { 15, 0, 2, {10.0, 10.2, 0, 0, 0, 0, 0, 0}}},
    {0, { 16, 0, 4, {1e6, 2.0, 0.5, 5e5, 0, 0, 0, 0}}},
    {0, { 50, 0, 5, {2.0, 0.0, 0.0, 1.0, 5.0, 0, 0, 0}}},
    {0, {100, 0, 3, {1.0, 1.0, 1.0, 0, 0, 0, 0, 0}}},

    {1, { 23, 0, 2, {3.0, 0.005, 0, 0, 0, 0, 0, 0}}},
    {1, { 26, 0, 5, {0.05, 0.6, 1.0, 0.9, 2.1, 0, 0, 0}}},
    {1, { 29, 0, 1, {60.0, 0, 0, 0, 0, 0, 0, 0}}},
    {1, { 31, 0, 5, {525.0, 0.2, 5.0, 0.1, 0.01, 0, 0, 0}}},
    {1, { 37, 0, 2, {1e6, 600.0, 0, 0, 0, 0, 0, 0}}},
    {1, { 41, 0, 3, {2.0, 0.01, 1.0, 0, 0, 0, 0, 0}}},
    {1, { 52, 0, 2, {900.0, 10.0, 0, 0, 0, 0, 0, 0}}},
    {1, { 53, 0, 3, {1.0, 5.0, 10.0, 0, 0, 0, 0, 0}}},
    {1, { 60, 0, 3, {2.0, 3.0, 20000.0, 0, 0, 0, 0, 0}}},
    {1, { 67, 0, 1, {10.0, 0, 0, 0, 0, 0, 0, 0}}},
    {1, { 74, 0, 2, {600.0, 400.0, 0, 0, 0, 0, 0, 0}}},
    {1, { 75, 0, 2, {4.0, 0.5, 0, 0, 0, 0, 0, 0}}},
    {1, { 76, 0, 3, {99.8, 100.2, 100.0, 0, 0, 0, 0, 0}}},
    {1, { 77, 0, 2, {30.0, 1.0, 0, 0, 0, 0, 0, 0}}},
    {1, { 78, 0, 2, {8.0, 0.01, 0, 0, 0, 0, 0, 0}}},
    {1, { 91, 0, 2, {900.0, 2.0, 0, 0, 0, 0, 0, 0}}},
    {1, { 93, 0, 2, {450.0, 1.0, 0, 0, 0, 0, 0, 0}}},

    {2, { 13, 0, 3, {4.0, 1.0, 3.0, 0, 0, 0, 0, 0}}},
    {2, { 19, 0, 1, {2.0, 0, 0, 0, 0, 0, 0, 0}}},
    {2, { 20, 0, 2, {5.0, 15.0, 0, 0, 0, 0, 0, 0}}},
    {2, { 22, 0, 3, {100.0, 4.0, 0.04, 0, 0, 0, 0, 0}}},
    {2, { 24, 0, 3, {5.0, 0.80, 0.9, 0, 0, 0, 0, 0}}},
    {2, { 28, 0, 2, {5.0, 1e-6, 0, 0, 0, 0, 0, 0}}},
    {2, { 30, 0, 2, {0.5, 100.0, 0, 0, 0, 0, 0, 0}}},
    {2, { 32, 0, 2, {2500.0, 0.5, 0, 0, 0, 0, 0, 0}}},
    {2, { 35, 0, 2, {1e-8, 5.0, 0, 0, 0, 0, 0, 0}}},
    {2, { 40, 0, 2, {21.0, 0.1, 0, 0, 0, 0, 0, 0}}},
    {2, { 42, 0, 2, {0.01, 10.0, 0, 0, 0, 0, 0, 0}}},
    {2, { 44, 0, 2, {3.0, 1.0, 0, 0, 0, 0, 0, 0}}},
    {2, { 49, 0, 3, {1500.0, 12.0, 1.0, 0, 0, 0, 0, 0}}},
    {2, { 54, 0, 4, {1e-4, 0.5, 2000.0, 1500.0, 0, 0, 0, 0}}},
    {2, { 56, 0, 5, {1.0, 2.0, 10.0, 10.0, 5.0, 0, 0, 0}}},
    {2, { 59, 0, 2, {65000.0, 0.1, 0, 0, 0, 0, 0, 0}}},
    {2, { 62, 0, 2, {800.0, 1.2, 0, 0, 0, 0, 0, 0}}},
    {2, { 63, 0, 1, {1.0, 0, 0, 0, 0, 0, 0, 0}}},
    {2, { 66, 0, 4, {1e7, 9.81, 0.01, 9810.0, 0, 0, 0, 0}}},
    {2, { 68, 0, 7, {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 10.0, 0}}},
    {2, { 72, 0, 4, {1.0, 1.5, 0.2, 0.001, 0, 0, 0, 0}}},
    {2, { 79, 0, 2, {0.001, 2.0, 0, 0, 0, 0, 0, 0}}},
    {2, { 80, 0, 2, {0.01, 5.0, 0, 0, 0, 0, 0, 0}}},
    {2, { 81, 0, 4, {3.0, 6.0, 200.0, 500.0, 0, 0, 0, 0}}},
    {2, { 82, 0, 2, {0.02, 2.0, 0, 0, 0, 0, 0, 0}}},
    {2, { 83, 0, 2, {25.0, 5.0, 0, 0, 0, 0, 0, 0}}},

    {3, { 10, 0, 3, {0.03, 5.0, 64.0, 0, 0, 0, 0, 0}}},
    {3, { 12, 0, 6, {0.1, 0.2, 1.0, 10.0, 1.0, 5.0, 0, 0}}},
    {3, { 27, 0, 4, {12.0, 0.5, 0.5, 1.5, 0, 0, 0, 0}}},
    {3, { 39, 0, 2, {1e-18, 1e-16, 0, 0, 0, 0, 0, 0}}},
    {3, { 43, 0, 2, {0.5, 10.25, 0, 0, 0, 0, 0, 0}}},
    {3, { 51, 0, 2, {0.5, 5.0, 0, 0, 0, 0, 0, 0}}},
    {3, { 57, 0, 2, {2.0, 1e-21, 0, 0, 0, 0, 0, 0}}},
    {3, { 61, 0, 4, {0.70710678, -0.70710678, 0.70710678, 0.70710678, 0, 0, 0, 0}}},
    {3, { 69, 0, 4, {1.55e-6, 1.8e-4, 1e-4, 0.1, 0, 0, 0, 0}}},
    {3, { 70, 0, 2, {32.0, 64.0, 0, 0, 0, 0, 0, 0}}},
    {3, { 71, 0, 3, {1e6, 1e-27, 10.0, 0, 0, 0, 0, 0}}},
    {3, { 73, 0, 2, {10.0, 0.2, 0, 0, 0, 0, 0, 0}}},
    {3, { 97, 0, 3, {10.0, 100.0, 98.0, 0, 0, 0, 0, 0}}},
    {3, { 99, 0, 1, {2.5, 0, 0, 0, 0, 0, 0, 0}}},

    {4, { 14, 0, 1, {0.2, 0, 0, 0, 0, 0, 0, 0}}},
    {4, { 25, 0, 2, {500.0, 20.0, 0, 0, 0, 0, 0, 0}}},
    {4, { 33, 0, 2, {0.3, 1200.0, 0, 0, 0, 0, 0, 0}}},
    {4, { 38, 0, 2, {0.5, 20.0, 0, 0, 0, 0, 0, 0}}},
    {4, { 46, 0, 2, {1.0, 2.0, 0, 0, 0, 0, 0, 0}}},
    {4, { 47, 0, 2, {100.0, 0.6, 0, 0, 0, 0, 0, 0}}},
    {4, { 58, 0, 2, {1.2, 500.0, 0, 0, 0, 0, 0, 0}}},
    {4, { 65, 0, 5, {5e5, 2e3, 1025.0, 10.0, 2.0, 0, 0, 0}}},
    {4, { 84, 0, 1, {1.0, 0, 0, 0, 0, 0, 0, 0}}},
    {4, { 85, 0, 4, {200.0, 18.0, 10.0, 30.0, 0, 0, 0, 0}}},
    {4, { 86, 0, 1, {2.5, 0, 0, 0, 0, 0, 0, 0}}},
    {4, { 87, 0, 2, {90.0, 85.0, 0, 0, 0, 0, 0, 0}}},
    {4, { 88, 0, 1, {80.0, 0, 0, 0, 0, 0, 0, 0}}},
    {4, { 89, 0, 2, {0.01, 1.0, 0, 0, 0, 0, 0, 0}}},

    {5, { 17, 0, 1, {0.2, 0, 0, 0, 0, 0, 0, 0}}},
    {5, { 18, 0, 3, {0.0, 255.0, 8.0, 0, 0, 0, 0, 0}}},
    {5, { 21, 0, 2, {-80.0, 0.1, 0, 0, 0, 0, 0, 0}}},
    {5, { 34, 0, 4, {1.0, 1.0, 0.95, 50.0, 0, 0, 0, 0}}},
    {5, { 36, 0, 2, {10.0, 1.0, 0, 0, 0, 0, 0, 0}}},
    {5, { 48, 0, 4, {40.0, 1.0, 1.0, 1.0, 0, 0, 0, 0}}},
    {5, { 55, 0, 4, {1.0, 0.1, 10.0, 10.0, 0, 0, 0, 0}}},
    {5, { 64, 0, 2, {-35.0, -30.0, 0, 0, 0, 0, 0, 0}}},
    {5, { 90, 0, 1, {1.2, 0, 0, 0, 0, 0, 0, 0}}},
    {5, { 92, 0, 1, {-40.0, 0, 0, 0, 0, 0, 0, 0}}},
    {5, { 94, 0, 2, {37.0, 5.0, 0, 0, 0, 0, 0, 0}}},
    {5, { 95, 0, 6, {100.0, 50.0, 1e-6, 1000.0, 1.0, 0.01, 0, 0}}},
    {5, { 96, 0, 1, {60.0, 0, 0, 0, 0, 0, 0, 0}}},
    {5, { 98, 0, 3, {1.5, 1.0, 80.0, 0, 0, 0, 0, 0}}}
}};

inline bool dispatch_one(const SoakCase& sc, bool& safe) noexcept {
    switch (sc.owner) {
        case 0: return cd::dispatch_core_pillars(sc.frame, safe);
        case 1: return cd::dispatch_ics_pillars(sc.frame, safe);
        case 2: return cd::dispatch_aerospace_pillars(sc.frame, safe);
        case 3: return cd::dispatch_net_pillars(sc.frame, safe);
        case 4: return cd::dispatch_motion_pillars(sc.frame, safe);
        case 5: return cd::dispatch_vision_pillars(sc.frame, safe);
        default: return false;
    }
}
} // namespace

int main() {
    std::cout << "=================================================================\n"
              << "  INDUSTRIAL RK4 CLOSED-LOOP TWINS + 1M ZERO-HEAP SOAK SUITE\n"
              << "=================================================================\n";

    // 1. Original 12 Coupled RK4 Physical Digital Twins (Nominal + Fault/Attack)
    bool tripped = false;
    REQUIRE(tw::simulate_p31_hvdc_fault(525.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p31_hvdc_fault(950.0, tripped) && tripped);

    REQUIRE(tw::simulate_p41_swing(1.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p41_swing(1.5, tripped) && tripped);

    REQUIRE(tw::simulate_p37_smr(1.0, 1e6, tripped) && !tripped);
    REQUIRE(tw::simulate_p37_smr(0.1, 5e4, tripped) && tripped);

    REQUIRE(tw::simulate_p74_msr(0.8, tripped) && !tripped);
    REQUIRE(tw::simulate_p74_msr(0.0, tripped) && tripped);

    REQUIRE(tw::simulate_p25_etcs(500.0, 1.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p25_etcs(280.0, 0.0, tripped) && tripped);

    REQUIRE(tw::simulate_p89_maglev(0.5, tripped) && !tripped);
    REQUIRE(tw::simulate_p89_maglev(6.0, tripped) && tripped);

    REQUIRE(tw::simulate_p24_scramjet(0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p24_scramjet(0.20, tripped) && tripped);

    REQUIRE(tw::simulate_p40_eclss(0.05, 0.01, tripped) && !tripped);
    REQUIRE(tw::simulate_p40_eclss(0.0, 0.0, tripped) && tripped);

    REQUIRE(tw::simulate_p48_bioreactor(0.5, tripped) && !tripped);
    REQUIRE(tw::simulate_p48_bioreactor(4.0, tripped) && tripped);

    double bsl4_pa = 0.0;
    REQUIRE(tw::simulate_p92_bsl4(0.0, bsl4_pa, tripped) && !tripped);
    REQUIRE(sentinel::century::tier3::p15_deception_twin_consistent(bsl4_pa, -40.0));
    REQUIRE(!sentinel::century::tier3::p15_deception_twin_consistent(bsl4_pa + 2.0, -40.0));
    REQUIRE(tw::simulate_p92_bsl4(20.0, bsl4_pa, tripped) && tripped);

    const double p12_err = tw::verify_p12_rk4_vs_analytical();
    REQUIRE(p12_err < 1e-6);

    // 2. Directive #6 Expansion: 12 New Coupled RK4 Twins (24 Total)
    REQUIRE(tw::simulate_p21_mrna_cryo(3.8, tripped) && !tripped);
    REQUIRE(tw::simulate_p21_mrna_cryo(6.0, tripped) && tripped);

    REQUIRE(tw::simulate_p23_fusion_mhd(0.0, 0.002, tripped) && !tripped);
    REQUIRE(tw::simulate_p23_fusion_mhd(3.0, 0.02, tripped) && tripped);

    REQUIRE(tw::simulate_p29_swro_pressure(0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p29_swro_pressure(15.0, tripped) && tripped);

    REQUIRE(tw::simulate_p32_ntp_core(0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p32_ntp_core(0.5, tripped) && tripped);

    REQUIRE(tw::simulate_p38_crane_sway(0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p38_crane_sway(8.0, tripped) && tripped);

    REQUIRE(tw::simulate_p54_tps(1500.0, 10.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p54_tps(4000.0, 0.0, tripped) && tripped);

    REQUIRE(tw::simulate_p59_haps_flight(0.0, 0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p59_haps_flight(300.0, 0.005, tripped) && tripped);

    REQUIRE(tw::simulate_p62_isru(0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p62_isru(40.0, tripped) && tripped);

    REQUIRE(tw::simulate_p78_spent_fuel(0.05, 0.05, 0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p78_spent_fuel(0.0, 0.20, 0.01, tripped) && tripped);

    REQUIRE(tw::simulate_p82_idss_docking(0.0, 0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p82_idss_docking(0.05, 2.0, tripped) && tripped);

    REQUIRE(tw::simulate_p84_hydrofoil(0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p84_hydrofoil(4.0, tripped) && tripped);

    REQUIRE(tw::simulate_p97_dilution(0.0, 0.0, tripped) && !tripped);
    REQUIRE(tw::simulate_p97_dilution(5.0, 2.0, tripped) && tripped);

    std::cout << "[RK4] 24/24 coupled digital twins passed (nominal + fault/attack; P12 RK4-vs-exact err="
              << p12_err << ")\n";

    // 3. 1,000,000-Frame Zero-Heap Soak Across ALL 95 Wire Pillars (Round-Robin)
    constexpr uint64_t kSoakFrames = 1000000ULL;
    uint64_t bad_count = 0ULL;
    g_alloc_count.store(0ULL, std::memory_order_relaxed);
    g_track_allocs.store(true, std::memory_order_release);

    const auto t0 = std::chrono::steady_clock::now();
    for (uint64_t i = 0; i < kSoakFrames; ++i) {
        bool safe = false;
        if (!dispatch_one(kSoakCases[static_cast<size_t>(i % kSoakCases.size())], safe) || !safe) {
            ++bad_count;
        }
    }
    const auto t1 = std::chrono::steady_clock::now();

    g_track_allocs.store(false, std::memory_order_release);
    const uint64_t pillar_allocs = g_alloc_count.load(std::memory_order_relaxed);
    const double mean_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(kSoakFrames);

    std::cout << "[SOAK] 1,000,000 frames (95 wire pillars): heap_allocs=" << pillar_allocs
              << " | mean=" << mean_ns << " ns/frame | bad=" << bad_count << "\n";
    REQUIRE(bad_count == 0ULL && pillar_allocs == 0ULL && mean_ns < 120.0);

    // 4. 1,000,000-Iteration Zero-Heap Soak Across ALL 14 Frontier Gates (F1-F14)
    using namespace sentinel::century::frontier;
    const std::array<float, 3> modes = {1.0f, 2.0f, 3.0f};
    uint64_t fr_fail = 0ULL;
    g_alloc_count.store(0ULL, std::memory_order_relaxed);
    g_track_allocs.store(true, std::memory_order_release);

    for (uint64_t i = 0; i < 1000000ULL; ++i) {
        const double x = static_cast<double>(i & 7U) * 0.01;
        const bool ok =
            f1_neuro_symbolic_cbf_pass(x, 0.5) &&
            f2_disentangle_fault_vs_attack(0.8, 0.6) == CausalDiagnosis::CYBER_ATTACK &&
            f3_betti_persistence_safe(1, -1, 1) &&
            f4_gnn_laplacian_safe(0.5 + x) &&
            f5_pinn_pde_residual_safe(1e-3) &&
            f6_fno_spectral_safe(modes) &&
            f7_koopman_linear_safe(0.05) &&
            f8_wavelet_thd_safe(3.2) &&
            f9_packet_mae_safe(0.1) &&
            f10_crossbus_infonce_safe(0.85) &&
            f11_saferl_shield_action(5.0, -1.0, 1.0) == 1.0 &&
            f12_liquid_ssm_decay(1.0, 1.0) > 0.36 &&
            f13_physics_diffusion_sample_valid(0.5, 0.0, 1.0) &&
            f14_ttt_update_allowed(0.01, 0.5);
        if (!ok) ++fr_fail;
    }

    g_track_allocs.store(false, std::memory_order_release);
    const uint64_t fr_allocs = g_alloc_count.load(std::memory_order_relaxed);
    std::cout << "[SOAK] 1,000,000 iterations (F1-F14): heap_allocs=" << fr_allocs
              << " | fail=" << fr_fail << "\n";
    REQUIRE(fr_fail == 0ULL && fr_allocs == 0ULL);

    std::cout << "[PASS] Industrial RK4 twins (24/24) + 2M zero-heap soak checks verified.\n";
    return 0;
}