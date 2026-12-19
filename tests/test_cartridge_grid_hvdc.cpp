#include "sentinel/sdk/abi.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <iostream>
#include <limits>
#include <string>

#define REQUIRE(cond)                                                              \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::cerr << "[FAIL] Line " << __LINE__ << ": " #cond << std::endl;   \
            return 1;                                                              \
        }                                                                          \
    } while (0)

#ifndef GRID_HVDC_PLUGIN_PATH
#define GRID_HVDC_PLUGIN_PATH "./grid_hvdc_cartridge_plugin.so"
#endif

namespace {
uint64_t g_logs = 0;
uint64_t g_metrics = 0;

void mock_log(int, const char*, const char*) { ++g_logs; }
void mock_metric(const char*, uint64_t delta) { g_metrics += delta; }

void write_u32_le(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFFU);
    p[1] = static_cast<uint8_t>((v >> 8U) & 0xFFU);
    p[2] = static_cast<uint8_t>((v >> 16U) & 0xFFU);
    p[3] = static_cast<uint8_t>((v >> 24U) & 0xFFU);
}
void write_f64_le(uint8_t* p, double v) { std::memcpy(p, &v, sizeof(double)); }
} // namespace

int main() {
    void* handle = dlopen(GRID_HVDC_PLUGIN_PATH, RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        std::cerr << "[FAIL] dlopen failed: " << dlerror() << std::endl;
        return 1;
    }

    using GetDescFn = const SentinelPluginDescriptor* (*)(void);
    auto get_desc = reinterpret_cast<GetDescFn>(dlsym(handle, "sentinel_plugin_get_descriptor"));
    REQUIRE(get_desc != nullptr);
    const SentinelPluginDescriptor* desc = get_desc();
    REQUIRE(desc != nullptr);
    REQUIRE(desc->magic == SENTINEL_SDK_MAGIC);
    REQUIRE(std::string(desc->plugin_id) == "org.aryorithm.cartridge.grid_hvdc");

    SentinelHostInterface host{};
    host.engine_version = 1ULL;
    host.log_message = mock_log;
    host.emit_metric_counter = mock_metric;
    REQUIRE(desc->init_fn(&host) == 0);
    REQUIRE(g_logs == 1ULL);

    // 1. P31 HVDC nominal -> PASS
    std::array<uint8_t, 44> hvdc{};
    write_u32_le(hvdc.data(), 0x48564443U);
    write_f64_le(hvdc.data() + 4, 525.0);
    write_f64_le(hvdc.data() + 12, 0.2);
    write_f64_le(hvdc.data() + 20, 5.0);
    write_f64_le(hvdc.data() + 28, 0.1);
    write_f64_le(hvdc.data() + 36, 0.01);
    SentinelRawPacket p_hvdc{hvdc.data(), hvdc.size(), 0, 0, 0x0800, 17, 0};
    REQUIRE(desc->dissect_fn(&p_hvdc).verdict == SENTINEL_VERDICT_PASS);

    // 2. P31 HVDC overvoltage breach -> KERNEL_DROP (0x0031)
    write_f64_le(hvdc.data() + 4, 920.0);
    const auto r_hvdc_bad = desc->dissect_fn(&p_hvdc);
    REQUIRE(r_hvdc_bad.verdict == SENTINEL_VERDICT_KERNEL_DROP && r_hvdc_bad.rule_id == 0x0031U);

    // 3. P31 NaN fail-closed
    write_f64_le(hvdc.data() + 4, std::numeric_limits<double>::quiet_NaN());
    REQUIRE(desc->dissect_fn(&p_hvdc).verdict == SENTINEL_VERDICT_KERNEL_DROP);

    // 4. P41 Synchrocheck nominal -> PASS
    std::array<uint8_t, 28> sync{};
    write_u32_le(sync.data(), 0x53594E43U);
    write_f64_le(sync.data() + 4, 2.5);
    write_f64_le(sync.data() + 12, 0.02);
    write_f64_le(sync.data() + 20, 1.5);
    SentinelRawPacket p_sync{sync.data(), sync.size(), 0, 0, 0x0800, 17, 0};
    REQUIRE(desc->dissect_fn(&p_sync).verdict == SENTINEL_VERDICT_PASS);

    // 5. P41 Out-of-phase breach (8.5 deg > 5.0 deg) -> KERNEL_DROP (0x0041)
    write_f64_le(sync.data() + 4, 8.5);
    const auto r_sync_bad = desc->dissect_fn(&p_sync);
    REQUIRE(r_sync_bad.verdict == SENTINEL_VERDICT_KERNEL_DROP && r_sync_bad.rule_id == 0x0041U);
    REQUIRE(g_metrics == 3ULL);

    // 6. Unknown magic -> KERNEL_DROP (0x3141)
    std::array<uint8_t, 12> bogus{};
    SentinelRawPacket p_bogus{bogus.data(), bogus.size(), 0, 0, 0x0800, 17, 0};
    REQUIRE(desc->dissect_fn(&p_bogus).rule_id == 0x3141U);

    // 7. 100,000-frame hot-path latency probe
    write_f64_le(sync.data() + 4, 2.0);
    const auto t0 = std::chrono::steady_clock::now();
    volatile uint32_t sink = 0;
    for (int i = 0; i < 100000; ++i) {
        sink += static_cast<uint32_t>(desc->dissect_fn(&p_sync).verdict);
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double mean_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / 100000.0;
    REQUIRE(sink == 0U);
    REQUIRE(mean_ns < 120.0);

    desc->shutdown_fn();
    dlclose(handle);
    std::cout << "[PASS] Cartridge P31/P41 (L2): ABI plugin loaded, safety/NaN gates & latency ("
              << mean_ns << " ns/frame) verified.\n";
    return 0;
}