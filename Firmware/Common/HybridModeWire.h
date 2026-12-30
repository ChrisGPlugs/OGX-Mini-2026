#pragma once
#include <cstdint>

namespace hybrid_mode {
// Keep the existing 32-byte input / 8-byte output layout and legacy IDs.
// Never interpret the old periodic SET_DRIVER (3) as an explicit request.
inline constexpr uint8_t request_id = 6;
inline constexpr uint8_t query_id = 7;
inline constexpr uint8_t input_size = 32;
inline constexpr uint8_t output_size = 8;

inline constexpr bool valid_command(uint8_t id, uint8_t expected_id,
                                    unsigned received, uint8_t length, uint8_t index)
{
    return id == expected_id && received == input_size && length == input_size && index == 0;
}

// A deliberate exact combo held for three timer intervals; no repeat while
// held, independent of any cached output mode. Disconnect releases the latch.
class Hold {
public:
    bool update(bool connected, uint32_t combo, uint8_t requested, unsigned intervals) {
        if (!connected || !requested || !combo) {
            reset();
            return false;
        }
        if (combo != combo_) {
            combo_ = combo;
            held_ = 0;
            fired_ = false;
            return false;
        }
        if (fired_ || ++held_ < intervals) return false;
        fired_ = true;
        return true;
    }
    void reset() { combo_ = 0; held_ = 0; fired_ = false; }
private:
    uint32_t combo_ = 0;
    unsigned held_ = 0;
    bool fired_ = false;
};

// Only the RP2040 can decide whether the requested mode is supported.
inline constexpr bool should_apply(uint8_t requested, uint8_t current, bool supported) {
    return requested != 0 && requested != current && supported;
}
}
