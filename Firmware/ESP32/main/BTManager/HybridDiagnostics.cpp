#if defined(OGXM_DYNAMIGHT_DVD_DONGLE)
#include "BTManager/HybridDiagnostics.h"
#include "HybridDiagWire.h"
#include "btstack.h"
#include "esp_timer.h"
#include "esp_system.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
using namespace hybrid_wire;

namespace {
Status state{};
Name name{};
uint32_t last_report = 0, previous_reports = 0, previous_sample = 0;
uint16_t current_handle = 0xffff;
constexpr unsigned event_capacity = 64;
Event events[event_capacity]{};
uint8_t le_scan_state = 0;
uint32_t le_adv_count = 0, previous_adv_count = 0, previous_adv_sample = 0;
uint16_t le_adv_per_s = 0;
uint32_t event_seq = 0, sent_seq = 0;
bool send_commit = true;
uint32_t now_ms() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

void record(uint8_t code, uint16_t handle, uint8_t stage = 0, int status = 0,
            uint16_t detail = 0, uint16_t vid = 0, uint16_t pid = 0) {
    ++event_seq;
    events[(event_seq - 1) % event_capacity] = Event{event_seq, now_ms(), handle, code, stage,
        static_cast<int16_t>(status), detail, vid, pid};
}
bool slot0(uni_hid_device_t* d) { return d && uni_hid_device_get_idx_for_instance(d) == 0; }
void identity(uni_hid_device_t* d) {
    state.vid = d->vendor_id;
    state.pid = d->product_id;
    state.controller_type = static_cast<uint8_t>(d->controller_type);
    auto link = gap_get_connection_type(d->conn.handle);
    state.link = link == GAP_CONNECTION_LE ? 2 : link == GAP_CONNECTION_ACL ? 1 : 0;
    name.generation = state.generation;
    std::snprintf(name.text, sizeof(name.text), "%s", d->name);
}
void start(uni_hid_device_t* d) {
    if (state.state != NONE && current_handle == d->conn.handle) return;
    const uint32_t generation = state.generation + 1;
    state = Status{};
    state.generation = generation;
    current_handle = d->conn.handle;
    state.state = LINK;
    state.report_age_ms = 0xffffffffu;
    last_report = previous_reports = 0;
    previous_sample = now_ms();
    identity(d);
}
int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
}

void hybrid_diag::connected(uni_hid_device_t* d) {
    if (!slot0(d)) return;
    start(d);
    identity(d);
    record(CONNECTED, d->conn.handle, 0, 0, 0, d->vendor_id, d->product_id);
}
void hybrid_diag::ready(uni_hid_device_t* d) {
    if (!slot0(d)) return;
    start(d);
    identity(d);
    state.state = READY;
    record(READY_EVENT, d->conn.handle, 0, 0, 0, d->vendor_id, d->product_id);
}
void hybrid_diag::disconnected(uni_hid_device_t* d) {
    if (!slot0(d)) return;
    record(DISCONNECTED, d->conn.handle, 0, 0, 0, d->vendor_id, d->product_id);
    // Classic teardown can invalidate the handle before this slot callback.
    // Slot zero is the only reported slot; the invalid handle is not a new link.
    if (current_handle == d->conn.handle || d->conn.handle == 0xffff) {
        state.state = NONE;
        state.battery = 0;
        current_handle = 0xffff;
    }
}
void hybrid_diag::battery(uni_hid_device_t* d, uint8_t level) {
    if (slot0(d) && current_handle == d->conn.handle && level != UNI_CONTROLLER_BATTERY_NOT_AVAILABLE)
        state.battery = level;
}

// Raw reports, not just changes in processed gamepad state. Never copy raw
// HID contents or Bluetooth keys; diagnostic counters only.
extern "C" void uni_diag_on_input_report(struct uni_hid_device_s* d, const uint8_t*, uint16_t len) {
    if (!slot0(d) || !len || d->conn.handle == 0xffff) return;
    start(d);
    const auto now = now_ms();
    if (state.reports) state.max_gap_ms = std::max<uint16_t>(state.max_gap_ms,
        static_cast<uint16_t>(std::min<uint32_t>(now - last_report, 65535)));
    ++state.reports;
    last_report = now;
}
extern "C" void ogxm_trace_le_security(uint16_t h, uint8_t stage, uint8_t status, uint8_t detail) {
    record(SECURITY, h, stage, status, detail);
}
extern "C" void ogxm_trace_le_lifecycle(uint16_t h, uint8_t stage, int status, uint16_t detail) {
    record(LE_LIFECYCLE, h, stage, status, detail);
}
extern "C" void ogxm_trace_le_scan(uint8_t requested) {
    le_scan_state = requested ? 2 : 1;
}
extern "C" void ogxm_trace_le_advertisement(void) {
    ++le_adv_count;
}
extern "C" void ogxm_hid_map_diag(uint16_t h, uint8_t stage, uint8_t status, uint16_t detail) {
    record(REPORT_MAP, h, stage, status, detail);
}
extern "C" void ogxm_trace_xbox_command(uint16_t h, uint8_t stage, int status, uint16_t detail) {
    record(XBOX_COMMAND, h, stage, status, detail);
}
extern "C" void ogxm_trace_early_params(uint16_t h, uint8_t stage, int status, uint16_t detail) {
    record(EARLY_PARAMS, h, stage, status, detail);
}
extern "C" void uni_diag_on_device_information(const uint8_t* packet, uint16_t size) {
    if (size < 13 || hci_event_gattservice_meta_get_subevent_code(packet) != GATTSERVICE_SUBEVENT_DEVICE_INFORMATION_PNP_ID) return;
    if (gattservice_subevent_device_information_pnp_id_get_att_status(packet) != 0) return;
    const auto h = gattservice_subevent_device_information_pnp_id_get_con_handle(packet);
    const auto vid = gattservice_subevent_device_information_pnp_id_get_vendor_id(packet);
    const auto pid = gattservice_subevent_device_information_pnp_id_get_product_id(packet);
    record(PNP, h, 0, 0, gattservice_subevent_device_information_pnp_id_get_product_version(packet), vid, pid);
    if (current_handle == h) { state.vid = vid; state.pid = pid; }
}

void hybrid_diag::publish(I2CDriver& driver) {
    const auto now = now_ms();
    const auto elapsed = now - previous_sample;
    if (elapsed) state.reports_per_s = state.state == NONE ? 0 :
        static_cast<uint16_t>(std::min<uint64_t>(65535, uint64_t(state.reports - previous_reports) * 1000 / elapsed));
    const auto adv_elapsed = now - previous_adv_sample;
    if (adv_elapsed) le_adv_per_s = static_cast<uint16_t>(std::min<uint64_t>(
        65535, uint64_t(le_adv_count - previous_adv_count) * 1000 / adv_elapsed));
    previous_adv_count = le_adv_count;
    previous_adv_sample = now;
    previous_reports = state.reports;
    previous_sample = now;
    state.uptime_ms = now;
    state.report_age_ms = state.reports ? now - last_report : 0xffffffffu;
    driver.write_diagnostic(make(STATUS, state));
    if (state.state != NONE) driver.write_diagnostic(make(NAME, name));
    if (send_commit) {
        Frame frame{};
        frame.kind = COMMIT;
        constexpr char sha[] = OGXM_ESP_BUILD_COMMIT;
        if (sizeof(sha) == 41) {
            for (size_t i = 0; i < 20; ++i) {
                const int hi = hex_digit(sha[i*2]), lo = hex_digit(sha[i*2+1]);
                if (hi < 0 || lo < 0) break;
                frame.data[i] = uint8_t((hi << 4) | lo);
            }
        }
        driver.write_diagnostic(frame);
    } else {
        Version ver{};
        std::snprintf(ver.text, sizeof(ver.text), "%s", FIRMWARE_VERSION);
        ver.reset_reason = static_cast<uint8_t>(esp_reset_reason());
        ver.le_scan_state = le_scan_state;
        ver.le_adv_per_s = le_adv_per_s;
        driver.write_diagnostic(make(VERSION, ver));
    }
    send_commit = !send_commit;
    // Best effort under congestion, no eviction of controller packets.
    if (event_seq - sent_seq > event_capacity) sent_seq = event_seq - event_capacity;
    for (unsigned i = 0; i < 2 && sent_seq != event_seq; ++i) {
        if (!driver.write_diagnostic(make(EVENT, events[sent_seq % event_capacity]))) break;
        ++sent_seq;
    }
}
#endif
