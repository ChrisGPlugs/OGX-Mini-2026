#include "../../Common/HybridModeWire.h"
#include <cassert>

using namespace hybrid_mode;

int main() {
    // Existing pad/RGB/diagnostic IDs cannot be interpreted as mode control.
    for (uint8_t id = 0; id <= 5; ++id) {
        assert(!valid_command(id, request_id, 32, 32, 0));
        assert(!valid_command(id, query_id, 32, 32, 0));
    }
    assert(valid_command(request_id, request_id, 32, 32, 0));
    assert(valid_command(query_id, query_id, 32, 32, 0));
    assert(!valid_command(query_id, request_id, 32, 32, 0));
    assert(!valid_command(request_id, request_id, 31, 32, 0));
    assert(!valid_command(request_id, request_id, 32, 31, 0));
    assert(!valid_command(request_id, request_id, 32, 32, 1));

    constexpr uint8_t xbox = 1, webapp = 100, ps3 = 5;
    static_assert(input_size == 32 && output_size == 8);
    assert(!should_apply(0, webapp, true));
    assert(!should_apply(webapp, webapp, true));
    assert(!should_apply(255, webapp, false));
    assert(should_apply(xbox, webapp, true));
    assert(should_apply(webapp, xbox, true));

    Hold hold;
    // A boot with any saved ESP32 mode cannot create a combo request.
    for (int i = 0; i < 12; ++i)
        assert(!hold.update(true, 0, 0, 3));
    constexpr uint32_t webapp_combo = 0x12340000, xbox_combo = 0x43210001;
    assert(!hold.update(true, webapp_combo, webapp, 3));
    assert(!hold.update(true, webapp_combo, webapp, 3));
    assert(!hold.update(true, webapp_combo, webapp, 3));
    assert(hold.update(true, webapp_combo, webapp, 3));
    for (int i = 0; i < 12; ++i)
        assert(!hold.update(true, webapp_combo, webapp, 3));
    // Can select the same combo again after release, regardless of the ESP32
    // mirror: the RP2040 may have been changed through the USB settings page.
    assert(!hold.update(true, 0, 0, 3));
    for (int i = 0; i < 3; ++i) assert(!hold.update(true, webapp_combo, webapp, 3));
    assert(hold.update(true, webapp_combo, webapp, 3));
    // Short press or disconnect cannot trigger a request.
    assert(!hold.update(true, xbox_combo, xbox, 3));
    assert(!hold.update(true, xbox_combo, xbox, 3));
    assert(!hold.update(false, xbox_combo, xbox, 3));
    for (int i = 0; i < 3; ++i) assert(!hold.update(true, xbox_combo, xbox, 3));
    assert(hold.update(true, xbox_combo, xbox, 3));
    hold.reset();
    assert(!hold.update(true, xbox_combo, xbox, 3));
    assert(!hold.update(true, xbox_combo, xbox, 3));
    assert(!hold.update(true, webapp_combo, ps3, 3));
    assert(!hold.update(true, webapp_combo, ps3, 3));
    assert(!hold.update(true, webapp_combo, ps3, 3));
    assert(hold.update(true, webapp_combo, ps3, 3));
}
