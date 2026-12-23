#include "sentinel/sdk/abi.hpp"
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <iostream>
#include <limits>
#include <string>

#define REQUIRE(cond) do { if (!(cond)) { std::cerr << "[FAIL] Line " << __LINE__ << ": " #cond << std::endl; return 1; } } while (0)
#ifndef GRID_HVDC_PLUGIN_PATH
#define GRID_HVDC_PLUGIN_PATH "./grid_hvdc_cartridge_plugin.so"
#endif

namespace {
uint64_t g_logs = 0, g_metrics = 0;
void mock_log(int, const char*, const char*) { ++g_logs; }
void mock_metric(const char*, uint64_t delta) { g_metrics += delta; }
void write_u32_le(uint8_t* p, uint32_t v) { p[0] = v & 0xFFU; p[1] = (v >> 8U) & 0xFFU; p[2] = (v >> 16U) & 0xFFU; p[3] = (v >> 24U) & 0xFFU; }
void write_f64_le(uint8_t* p, double v) { std::memcpy(p, &v, sizeof(double)); }
} // namespace

int main() {
    void* handle = dlopen(GRID_HVDC_PLUGIN_PATH, RTLD_NOW | RTLD_LOCAL);
    REQUIRE(handle != nullptr);
    using GetDescFn = const SentinelPluginDescriptor* (*)(void);
    auto get_desc = reinterpret_cast<GetDescFn>(dlsym(handle, "sentinel_plugin_get_descriptor"));
    REQUIRE(get_desc != nullptr);
    const auto* desc = get_desc();
    REQUIRE(desc && desc->magic == SENTINEL_SDK_MAGIC && std::string(desc->plugin_id) == "org.aryorithm.cartridge.grid_hvdc");

    SentinelHostInterface host{};
    host.engine_version = 1ULL; host.log_message = mock_log; host.emit_metric_counter = mock_metric;
    REQUIRE(desc->init_fn(&host) == 0 && g_logs == 1ULL);

    std::array<uint8_t, 44> hvdc{};
    write_u32_le(hvdc.data(), 0x48564443U);
    write_f64_le(hvdc.data() + 4, 525.0); write_f64_le(hvdc.data() + 12, 0.2);
    write_f64_le(hvdc.data() + 20, 5.0);  write_f64_le(hvdc.data() + 28, 0.1);
    write_f64_le(hvdc.data() + 36, 0.01);
    SentinelRawPacket p_hvdc{hvdc.data(), hvdc.size(), 0, 0, 0x0800, 17, 0};
    REQUIRE(desc->dissect_fn(&p_hvdc).verdict == SENTINEL_VERDICT_PASS);

    write_f64_le(hvdc.data() + 4, 920.0);
    const auto r_hb = desc->dissect_fn(&p_hvdc);
    REQUIRE(r_hb.verdict == SENTINEL_VERDICT_KERNEL_DROP && r_hb.rule_id == 0x0031U);

    write_f64_le(hvdc.data() + 4, std::numeric_limits<double>::quiet_NaN());
    REQUIRE(desc->dissect_fn(&p_hvdc).verdict == SENTINEL_VERDICT_KERNEL_DROP);

    std::array<uint8_t, 28> sync{};
    write_u32_le(sync.data(), 0x53594E43U);
    write_f64_le(sync.data() + 4, 2.5); write_f64_le(sync.data() + 12, 0.02); write_f64_le(sync.data() + 20, 1.5);
    SentinelRawPacket p_sync{sync.data(), sync.size(), 0, 0, 0x0800, 17, 0};
    REQUIRE(desc->dissect_fn(&p_sync).verdict == SENTINEL_VERDICT_PASS);

    write_f64_le(sync.data() + 4, 8.5);
    const auto r_sb = desc->dissect_fn(&p_sync);
    REQUIRE(r_sb.verdict == SENTINEL_VERDICT_KERNEL_DROP && r_sb.rule_id == 0x0041U && g_metrics == 3ULL);

    // Truncated HVDC frame fails closed with 0x3141
    std::array<uint8_t, 12> trunc_hvdc{};
    write_u32_le(trunc_hvdc.data(), 0x48564443U);
    SentinelRawPacket p_trunc{trunc_hvdc.data(), trunc_hvdc.size(), 0, 0, 0x0800, 17, 0};
    REQUIRE(desc->dissect_fn(&p_trunc).rule_id == 0x3141U);

    // Cooperative pass-through on foreign Modbus TCP frame
    const std::array<uint8_t, 12> modbus = {0x00, 0x01, 0x00, 0x00, 0x00, 0x06, 0x01, 0x03, 0x00, 0x00, 0x00, 0x03};
    SentinelRawPacket p_mb{modbus.data(), modbus.size(), 0, 0, 0x0800, 6, 0};
    REQUIRE(desc->dissect_fn(&p_mb).verdict == SENTINEL_VERDICT_PASS);

    write_f64_le(sync.data() + 4, 2.0);
    const auto t0 = std::chrono::steady_clock::now();
    volatile uint32_t sink = 0;
    for (int i = 0; i < 100000; ++i) sink += static_cast<uint32_t>(desc->dissect_fn(&p_sync).verdict);
    const auto t1 = std::chrono::steady_clock::now();
    const double mean_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / 100000.0;
    REQUIRE(sink == 0U && mean_ns < 120.0);

    desc->shutdown_fn(); dlclose(handle);
    std::cout << "[PASS] Cartridge P31/P41 (L2 + cooperative pass-through): " << mean_ns << " ns/frame.\n";
    return 0;
}