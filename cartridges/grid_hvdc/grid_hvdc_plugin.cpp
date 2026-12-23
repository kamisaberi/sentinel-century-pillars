#include "century/century.hpp"
#include "sentinel/sdk/abi.hpp"
#include <cstdint>
#include <cstring>

namespace {
const SentinelHostInterface* g_host = nullptr;
constexpr uint32_t kMagicHvdc = 0x48564443U; // "HVDC" LE
constexpr uint32_t kMagicSync = 0x53594E43U; // "SYNC" LE
constexpr size_t   kHvdcFrameLen = 4U + 5U * sizeof(double);
constexpr size_t   kSyncFrameLen = 4U + 3U * sizeof(double);

uint32_t read_u32_le(const uint8_t* p) noexcept {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8U) |
           (static_cast<uint32_t>(p[2]) << 16U) | (static_cast<uint32_t>(p[3]) << 24U);
}
double read_f64_le(const uint8_t* p) noexcept { double v = 0.0; std::memcpy(&v, p, sizeof(double)); return v; }

void set_threat(SentinelDissectorResult& res, uint32_t rule_id, uint32_t score, const char* name) noexcept {
    res.verdict = SENTINEL_VERDICT_KERNEL_DROP;
    res.rule_id = rule_id;
    res.threat_score = score;
    std::strncpy(res.threat_name, name, sizeof(res.threat_name) - 1U);
    res.threat_name[sizeof(res.threat_name) - 1U] = '\0';
}

int plugin_init(const SentinelHostInterface* host_iface) {
    g_host = host_iface;
    if (g_host && g_host->log_message)
        g_host->log_message(1, "GridHvdcCartridge", "P31 + P41 Cartridge Initialized.");
    return 0;
}
void plugin_shutdown() { g_host = nullptr; }

SentinelDissectorResult plugin_dissect(const SentinelRawPacket* packet) {
    SentinelDissectorResult res{};
    res.verdict = SENTINEL_VERDICT_PASS;
    if (!packet || !packet->data || packet->length < 4U) return res;

    const uint32_t magic = read_u32_le(packet->data);
    if (magic == kMagicHvdc) {
        if (packet->length < kHvdcFrameLen) { set_threat(res, 0x3141U, 950U, "P31_TRUNCATED_HVDC_FRAME"); return res; }
        if (!sentinel::century::tier1::p31_hvdc_lyapunov_safe(
                read_f64_le(packet->data + 4U), read_f64_le(packet->data + 12U),
                read_f64_le(packet->data + 20U), read_f64_le(packet->data + 28U),
                read_f64_le(packet->data + 36U))) {
            set_threat(res, 0x0031U, 990U, "P31_HVDC_LYAPUNOV_BREACH");
            if (g_host && g_host->emit_metric_counter) g_host->emit_metric_counter("hvdc_lyapunov_trips", 1ULL);
        }
        return res;
    }
    if (magic == kMagicSync) {
        if (packet->length < kSyncFrameLen) { set_threat(res, 0x3141U, 950U, "P41_TRUNCATED_SYNC_FRAME"); return res; }
        if (!sentinel::century::tier4::p41_synchrocheck_safe(
                read_f64_le(packet->data + 4U), read_f64_le(packet->data + 12U),
                read_f64_le(packet->data + 20U))) {
            set_threat(res, 0x0041U, 985U, "P41_SYNCHROCHECK_BREACH");
            if (g_host && g_host->emit_metric_counter) g_host->emit_metric_counter("synchrocheck_trips", 1ULL);
        }
        return res;
    }
    return res; // Cooperative pass-through for non-HVDC/SYNC protocols
}

const SentinelPluginDescriptor g_descriptor = {
    SENTINEL_SDK_MAGIC, SENTINEL_SDK_VERSION_MAJOR, SENTINEL_SDK_VERSION_MINOR, SENTINEL_TIER_NATIVE_CPP,
    "org.aryorithm.cartridge.grid_hvdc",
    "Grid HVDC Lyapunov & IEEE C37.118 Synchrocheck Cartridge (P31/P41)",
    "1.0.0", "HVDC_C37118", 4712U, 0U, plugin_init, plugin_shutdown, plugin_dissect
};
} // namespace
extern "C" ARY_SDK_API const SentinelPluginDescriptor* sentinel_plugin_get_descriptor(void) { return &g_descriptor; }