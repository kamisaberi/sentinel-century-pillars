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
ARYO CENTURY: 100 GRAND STRATEGIC PILLARS & 15 FRONTIER CONTRACTS (Shared SDK)
================================================================================
Consolidated strictly into the 5 Flagship Cartridges (ics, aerospace, net,
motion, vision) + Core Platform Hosts (blackbox-essential/sentinel, nexus).

Usage:
  aryo century <action> [options]

Actions:
  list [--tier 0..4] [--priority P0..P3] [--host <name>]
  info <P01..P100>
  stats
  verify
  bench-ics-p41 [plugin_path]   Benchmark P41 Synchrocheck inside ics_guard_dissector_plugin.so
  --plugin-desc
)" << std::endl;
}

int cmd_list(const std::vector<std::string>& args) {
    bool filter_tier = false, filter_prio = false, filter_host = false;
    uint8_t tier_val = 0;
    Priority prio_val = Priority::P0;
    std::string host_val;

    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--tier" && i + 1 < args.size()) {
            const std::string& v = args[++i];
            if (v.size() != 1 || v[0] < '0' || v[0] > '4') return 1;
            tier_val = static_cast<uint8_t>(v[0] - '0'); filter_tier = true;
        } else if (args[i] == "--priority" && i + 1 < args.size()) {
            if (!parse_priority(args[++i], prio_val)) return 1;
            filter_prio = true;
        } else if (args[i] == "--host" && i + 1 < args.size()) {
            host_val = args[++i]; filter_host = true;
        } else {
            std::cerr << "[-] Unknown option: " << args[i] << "\n";
            return 1;
        }
    }

    size_t shown = 0;
    for (const auto& p : kPillarRegistry) {
        if (filter_tier && p.tier != tier_val) continue;
        if (filter_prio && p.priority != prio_val) continue;
        if (filter_host && p.host_layer != host_val) continue;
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
                      << "Owner       : " << p.host_layer << "\n";
            return 0;
        }
    }
    std::cerr << "[-] Pillar not found: " << code << "\n";
    return 1;
}

int cmd_stats() {
    std::array<size_t, 5> by_tier{};
    std::array<size_t, 4> by_prio{};
    for (const auto& p : kPillarRegistry) {
        by_tier[p.tier]++;
        by_prio[static_cast<size_t>(p.priority)]++;
    }
    std::cout << "========================================================\n"
              << "  SENTINEL CENTURY PILLARS — 5-CARTRIDGE OWNERSHIP MAP\n"
              << "========================================================\n"
              << "Total Pillars   : " << kPillarRegistry.size() << "\n"
              << "ics-guard       : " << count_pillars_for_host("ics-guard") << "\n"
              << "ccsds-guard     : " << count_pillars_for_host("ccsds-guard") << "\n"
              << "net-guard       : " << count_pillars_for_host("net-guard") << "\n"
              << "motion-guard    : " << count_pillars_for_host("motion-guard") << "\n"
              << "vision-guard    : " << count_pillars_for_host("vision-guard") << "\n"
              << "Core Platform   : "
              << (count_pillars_for_host("blackbox-essential") +
                  count_pillars_for_host("blackbox-sentinel") +
                  count_pillars_for_host("sentinel-nexus") +
                  count_pillars_for_host("sentinel-shamir-vault")) << "\n"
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
    const bool fr_ok = frontier::f1_neuro_symbolic_cbf_pass(0.1, 0.5);

    std::vector<vault::VaultShard> shards;
    std::vector<uint8_t> out;
    const std::vector<uint8_t> sample = {'A', 'R', 'Y', 'O', '-', 'P', '4', '5'};
    const bool p45_ok = vault::P45ShamirVault::split(sample, 2, 3, shards) &&
                        vault::P45ShamirVault::reconstruct(std::vector<vault::VaultShard>{shards[0], shards[2]}, out) &&
                        (out == sample);

    std::cout << "[aryo-century] T0-T4 & Frontier : " << ((t0_ok && t1_ok && t2_ok && t3_ok && t4_ok && fr_ok) ? "PASS" : "FAIL") << "\n"
              << "[aryo-century] P45Vault         : " << (p45_ok ? "PASS" : "FAIL") << "\n";
    return (t0_ok && t1_ok && t2_ok && t3_ok && t4_ok && fr_ok && p45_ok) ? 0 : 1;
}

int cmd_bench_ics_p41(const std::string& plugin_path) {
#if defined(SENTINEL_HAS_PLUGIN_ABI)
    void* handle = dlopen(plugin_path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle) { std::cerr << "[-] dlopen failed: " << plugin_path << "\n"; return 1; }
    using GetDescFn = const SentinelPluginDescriptor* (*)(void);
    auto get_desc = reinterpret_cast<GetDescFn>(dlsym(handle, "sentinel_plugin_get_descriptor"));
    if (!get_desc) { dlclose(handle); return 1; }
    const auto* desc = get_desc();
    if (!desc || desc->magic != SENTINEL_SDK_MAGIC || desc->init_fn(nullptr) != 0) { dlclose(handle); return 1; }
    const std::string pid = desc->plugin_id ? desc->plugin_id : "unknown";

    std::array<uint8_t, 36> frame{};
    const uint32_t magic = dispatch::kCartMagic, count = 3U;
    const uint16_t pillar_id = 41U;
    const double vals[3] = {2.0, 0.01, 1.0};
    std::memcpy(frame.data(), &magic, 4);
    std::memcpy(frame.data() + 4, &pillar_id, 2);
    std::memcpy(frame.data() + 8, &count, 4);
    std::memcpy(frame.data() + 12, vals, sizeof(vals));
    const SentinelRawPacket pkt{frame.data(), frame.size(), 0, 0, 0x0800, 0, 0};

    constexpr int kIters = 100000;
    const auto t0 = std::chrono::steady_clock::now();
    volatile uint32_t sink = 0;
    for (int i = 0; i < kIters; ++i) sink += static_cast<uint32_t>(desc->dissect_fn(&pkt).verdict);
    const auto t1 = std::chrono::steady_clock::now();
    const double mean_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(kIters);

    desc->shutdown_fn(); dlclose(handle);
    std::cout << "[aryo-century] Cartridge: " << pid << "\n"
              << "[aryo-century] P41 Mean : " << mean_ns << " ns/frame (<120 ns SLA "
              << (mean_ns < 120.0 ? "PASS" : "FAIL") << ")\n";
    return (sink == 0U && mean_ns < 120.0) ? 0 : 1;
#else
    (void)plugin_path;
    return 1;
#endif
}
} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) { print_help(); return 0; }
    const std::string action = argv[1];
    if (action == "--plugin-desc") {
        std::cout << "[ext. century]          aryo century (list, info, stats, verify, bench-ics-p41) [100 Pillars Mapped to 5 Flagship Cartridges]";
        return 0;
    }
    if (action == "-h" || action == "--help" || action == "help") { print_help(); return 0; }

    std::vector<std::string> rest;
    for (int i = 2; i < argc; ++i) rest.emplace_back(argv[i]);

    if (action == "list")  return cmd_list(rest);
    if (action == "stats") return cmd_stats();
    if (action == "verify") return cmd_verify();
    if (action == "info") {
        if (rest.empty()) { std::cerr << "[-] Usage: aryo century info <P01..P100>\n"; return 1; }
        return cmd_info(rest[0]);
    }
    if (action == "bench-ics-p41") {
        return cmd_bench_ics_p41(rest.empty() ? "/usr/local/lib/blackbox/ics_guard_dissector_plugin.so" : rest[0]);
    }
    std::cerr << "[-] Error: Unknown century action '" << action << "'. Run 'aryo century --help'.\n";
    return 1;
}