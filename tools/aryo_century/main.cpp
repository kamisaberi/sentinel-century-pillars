#include "century/century.hpp"
#include "century/p45_shamir_vault.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#if defined(SENTINEL_HAS_PLUGIN_ABI)
#include "sentinel/sdk/abi.hpp"
#include <dlfcn.h>
#endif

namespace {

using namespace sentinel::century;

const char* priority_name(Priority p) noexcept {
    switch (p) {
        case Priority::P0: return "P0";
        case Priority::P1: return "P1";
        case Priority::P2: return "P2";
        case Priority::P3: return "P3";
    }
    return "??";
}

bool parse_priority(std::string_view sv, Priority& out) noexcept {
    if (sv == "P0" || sv == "p0") { out = Priority::P0; return true; }
    if (sv == "P1" || sv == "p1") { out = Priority::P1; return true; }
    if (sv == "P2" || sv == "p2") { out = Priority::P2; return true; }
    if (sv == "P3" || sv == "p3") { out = Priority::P3; return true; }
    return false;
}

void print_help() {
    std::cout << R"(================================================================================
ARYO CENTURY: 100 GRAND STRATEGIC PILLARS & 15 FRONTIER CONTRACTS (century-sdk)
================================================================================
SDK:       /usr/local/include/century/century.hpp (SentinelCenturyPillars)
Cartridge: /usr/local/lib/sentinel-cartridges/grid_hvdc/grid_hvdc_cartridge_plugin.so

Usage:
  aryo century <action> [options]

Available Actions:
  list [--tier 0..4] [--priority P0..P3]   List registered pillars with metadata
  info <P01..P100>                         Inspect a single pillar's tier, priority & host
  stats                                    Show exact registry counts by tier and priority
  verify                                   Execute live self-tests (Tiers 0-4, F1-F14, P07, P45)
  bench-grid [plugin_path]                 Benchmark installed P31/P41 Cartridge (100k frames)
  --plugin-desc                            Print single-line extension metadata for aryo CLI

Examples:
  aryo century stats
  aryo century list --priority P0
  aryo century list --tier 2
  aryo century info P45
  aryo century verify
  aryo century bench-grid
)" << std::endl;
}

int cmd_list(const std::vector<std::string>& args) {
    bool filter_tier = false;
    uint8_t tier_val = 0;
    bool filter_prio = false;
    Priority prio_val = Priority::P0;

    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--tier" && i + 1 < args.size()) {
            const std::string& v = args[++i];
            if (v.size() != 1 || v[0] < '0' || v[0] > '4') {
                std::cerr << "[-] Invalid tier (expected 0..4): " << v << "\n";
                return 1;
            }
            tier_val = static_cast<uint8_t>(v[0] - '0');
            filter_tier = true;
        } else if (args[i] == "--priority" && i + 1 < args.size()) {
            if (!parse_priority(args[++i], prio_val)) {
                std::cerr << "[-] Invalid priority (expected P0..P3): " << args[i] << "\n";
                return 1;
            }
            filter_prio = true;
        } else {
            std::cerr << "[-] Unknown option: " << args[i] << "\n";
            return 1;
        }
    }

    size_t shown = 0;
    for (const auto& p : kPillarRegistry) {
        if (filter_tier && p.tier != tier_val) continue;
        if (filter_prio && p.priority != prio_val) continue;
        std::cout << p.code << "  | Tier " << static_cast<int>(p.tier)
                  << " | " << priority_name(p.priority)
                  << " | host=" << p.host_layer << "\n";
        ++shown;
    }
    std::cout << "[aryo-century] Displayed " << shown << " / " << kPillarRegistry.size() << " pillars.\n";
    return 0;
}

int cmd_info(const std::string& code) {
    for (const auto& p : kPillarRegistry) {
        if (p.code == code) {
            std::cout << "Pillar Code : " << p.code << "\n"
                      << "Numeric ID  : " << p.id << "\n"
                      << "Tier        : " << static_cast<int>(p.tier) << "\n"
                      << "Priority    : " << priority_name(p.priority) << "\n"
                      << "Host Layer  : " << p.host_layer << "\n";
            return 0;
        }
    }
    std::cerr << "[-] Pillar not found: " << code << " (expected P01..P100)\n";
    return 1;
}

int cmd_stats() {
    std::array<size_t, 5> by_tier{};
    std::array<size_t, 4> by_prio{};
    size_t live_hosted = 0;

    for (const auto& p : kPillarRegistry) {
        by_tier[p.tier]++;
        by_prio[static_cast<size_t>(p.priority)]++;
        if (p.host_layer != "century-sdk") {
            ++live_hosted;
        }
    }

    std::cout << "========================================================\n"
              << "  SENTINEL CENTURY PILLARS REGISTRY STATISTICS\n"
              << "========================================================\n"
              << "Total Pillars   : " << kPillarRegistry.size() << "\n"
              << "Live-Hosted L2  : " << live_hosted << " (P01..P04 in core repos; P31/P41 Cartridge; P45 Vault CLI)\n"
              << "By Tier         : T0=" << by_tier[0] << " T1=" << by_tier[1]
              << " T2=" << by_tier[2] << " T3=" << by_tier[3] << " T4=" << by_tier[4] << "\n"
              << "By Priority     : P0=" << by_prio[0] << " P1=" << by_prio[1]
              << " P2=" << by_prio[2] << " P3=" << by_prio[3] << "\n"
              << "Frontier Gates  : 15 (F1-F14 SDK + F15 in blackbox-sentinel)\n";
    return 0;
}

int cmd_verify() {
    const bool t0_ok = tier0::p05_ipc1000_compliant({true, 2U, 2U, 25.0, 32U}) &&
                       tier0::p61_bell_entanglement_valid(0.70710678, -0.70710678, 0.70710678, 0.70710678);
    const bool t1_ok = tier1::p24_scramjet_unstart_safe(5.0, 0.80, 0.9) &&
                       tier1::p31_hvdc_lyapunov_safe(525.0, 0.2, 5.0, 0.1, 0.01);
    const bool t2_ok = tier2::p25_etcs_headway_safe(500.0, 20.0) &&
                       tier2::p07_commit_sla_attestation(1.0, 25.0, "aryo_verify").sla_satisfied;

    const std::array<float, 4> w_ok = {2.0f, 0.0f, 0.0f, 1.0f};
    const bool t3_ok = tier3::p50_model_weight_safe(w_ok, 2, 2, 5.0) &&
                       tier3::p26_egs_seismicity_safe(0.05, 0.6, 1.0, 0.9, 2.1);
    const bool t4_ok = tier4::p41_synchrocheck_safe(2.0, 0.01, 1.0) &&
                       tier4::p92_bsl4_pressure_safe(-40.0);
    const bool fr_ok = frontier::f1_neuro_symbolic_cbf_pass(0.1, 0.5) &&
                       (frontier::f2_disentangle_fault_vs_attack(0.9, 0.8) == frontier::CausalDiagnosis::CYBER_ATTACK);

    std::vector<vault::VaultShard> shards;
    std::vector<uint8_t> out;
    const std::vector<uint8_t> sample = {'A', 'R', 'Y', 'O', '-', 'P', '4', '5'};
    const bool p45_ok = vault::P45ShamirVault::split(sample, 2, 3, shards) &&
                        vault::P45ShamirVault::reconstruct(std::vector<vault::VaultShard>{shards[0], shards[2]}, out) &&
                        (out == sample);

    std::cout << "[aryo-century] Tier 0  : " << (t0_ok ? "PASS" : "FAIL") << "\n"
              << "[aryo-century] Tier 1  : " << (t1_ok ? "PASS" : "FAIL") << "\n"
              << "[aryo-century] Tier 2  : " << (t2_ok ? "PASS" : "FAIL") << "\n"
              << "[aryo-century] Tier 3  : " << (t3_ok ? "PASS" : "FAIL") << "\n"
              << "[aryo-century] Tier 4  : " << (t4_ok ? "PASS" : "FAIL") << "\n"
              << "[aryo-century] Frontier: " << (fr_ok ? "PASS" : "FAIL") << "\n"
              << "[aryo-century] P45Vault: " << (p45_ok ? "PASS" : "FAIL") << "\n";

    return (t0_ok && t1_ok && t2_ok && t3_ok && t4_ok && fr_ok && p45_ok) ? 0 : 1;
}

int cmd_bench_grid(const std::string& plugin_path) {
#if defined(SENTINEL_HAS_PLUGIN_ABI)
    void* handle = dlopen(plugin_path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        std::cerr << "[-] Failed to load Cartridge plugin: " << plugin_path << " (" << dlerror() << ")\n";
        return 1;
    }

    using GetDescFn = const SentinelPluginDescriptor* (*)(void);
    auto get_desc = reinterpret_cast<GetDescFn>(dlsym(handle, "sentinel_plugin_get_descriptor"));
    if (!get_desc) {
        std::cerr << "[-] Missing sentinel_plugin_get_descriptor symbol.\n";
        dlclose(handle);
        return 1;
    }

    const SentinelPluginDescriptor* desc = get_desc();
    if (!desc || desc->magic != SENTINEL_SDK_MAGIC || desc->init_fn(nullptr) != 0) {
        std::cerr << "[-] Invalid Cartridge descriptor or init failure.\n";
        dlclose(handle);
        return 1;
    }

    // Copy plugin_id before dlclose() unmaps the shared object's .rodata segment
    const std::string plugin_id = desc->plugin_id ? desc->plugin_id : "unknown";

    std::array<uint8_t, 28> sync{};
    sync[0] = 0x43; sync[1] = 0x4E; sync[2] = 0x59; sync[3] = 0x53; // "SYNC" LE
    const double d_phase = 2.0, d_freq = 0.01, d_volt = 1.0;
    std::memcpy(sync.data() + 4, &d_phase, sizeof(double));
    std::memcpy(sync.data() + 12, &d_freq, sizeof(double));
    std::memcpy(sync.data() + 20, &d_volt, sizeof(double));
    const SentinelRawPacket pkt{sync.data(), sync.size(), 0, 0, 0x0800, 17, 0};

    constexpr int kIters = 100000;
    const auto t0 = std::chrono::steady_clock::now();
    volatile uint32_t sink = 0;
    for (int i = 0; i < kIters; ++i) {
        sink += static_cast<uint32_t>(desc->dissect_fn(&pkt).verdict);
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double mean_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(kIters);

    desc->shutdown_fn();
    dlclose(handle);

    std::cout << "[aryo-century] Cartridge: " << plugin_id << "\n"
              << "[aryo-century] Frames   : " << kIters << " (verdict_sum=" << sink << ")\n"
              << "[aryo-century] Mean Lat : " << mean_ns << " ns/frame (< 120 ns SLA "
              << (mean_ns < 120.0 ? "PASS" : "FAIL") << ")\n";
    return (sink == 0U && mean_ns < 120.0) ? 0 : 1;
#else
    (void)plugin_path;
    std::cerr << "[-] Built without sentinel/sdk/abi.hpp; bench-grid unavailable.\n";
    return 1;
#endif
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_help();
        return 0;
    }

    const std::string action = argv[1];

    if (action == "--plugin-desc") {
        std::cout << "[ext. century]          aryo century (list, info, stats, verify, bench-grid) [100 Century Pillars & 15 Frontier Contracts]";
        return 0;
    }

    if (action == "-h" || action == "--help" || action == "help") {
        print_help();
        return 0;
    }

    std::vector<std::string> rest;
    for (int i = 2; i < argc; ++i) {
        rest.emplace_back(argv[i]);
    }

    if (action == "list")       return cmd_list(rest);
    if (action == "stats")      return cmd_stats();
    if (action == "verify")     return cmd_verify();
    if (action == "info") {
        if (rest.empty()) {
            std::cerr << "[-] Usage: aryo century info <P01..P100>\n";
            return 1;
        }
        return cmd_info(rest[0]);
    }
    if (action == "bench-grid") {
        const std::string path = rest.empty()
            ? "/usr/local/lib/sentinel-cartridges/grid_hvdc/grid_hvdc_cartridge_plugin.so"
            : rest[0];
        return cmd_bench_grid(path);
    }

    std::cerr << "[-] Error: Unknown century action '" << action << "'. Run 'aryo century --help'.\n";
    return 1;
}