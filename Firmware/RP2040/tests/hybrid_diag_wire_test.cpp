#include "../../Common/HybridDiagWire.h"
#include <cassert>
#include <cstddef>
#include <cstring>

using namespace hybrid_wire;

int main() {
    // Existing VERSION data occupies the first 25 bytes of a zero-filled 28-byte tail.
    static_assert(version == 1 && packet_id == 5);
    static_assert(sizeof(Version) == 28 && offsetof(Version, reset_reason) == 24);
    static_assert(offsetof(Version, le_scan_state) == 25 && offsetof(Version, le_adv_per_s) == 26);
    static_assert(PNP == 8 && LE_LIFECYCLE == 9);
    Frame legacy{};
    legacy.kind = VERSION;
    std::memcpy(legacy.data, "v1.1.0-pre.1", sizeof("v1.1.0-pre.1"));
    legacy.data[24] = 3;
    auto received = get<Version>(legacy);
    assert(std::strcmp(received.text, "v1.1.0-pre.1") == 0);
    assert(received.reset_reason == 3 && received.le_scan_state == 0 && received.le_adv_per_s == 0);
    Version current{};
    std::memcpy(current.text, "v1.1.0-pre.2", sizeof("v1.1.0-pre.2"));
    current.reset_reason = 1;
    current.le_scan_state = 2;
    current.le_adv_per_s = 300;
    auto frame = make(VERSION, current);
    assert(frame.length == 32 && frame.id == 5 && frame.protocol == 1 && frame.kind == VERSION);
    assert(frame.data[24] == 1 && frame.data[25] == 2);
    assert(frame.data[26] == 0x2c && frame.data[27] == 0x01);
    auto decoded = get<Version>(frame);
    assert(decoded.le_adv_per_s == 300);
}
