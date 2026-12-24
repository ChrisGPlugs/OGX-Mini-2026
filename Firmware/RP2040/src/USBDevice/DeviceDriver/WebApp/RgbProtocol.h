#ifndef OGXM_RGB_PROTOCOL_H
#define OGXM_RGB_PROTOCOL_H
#include <cstdint>
#include <cstddef>
#include "Board/RgbStatus.h"

namespace rgb_protocol {
    // Separate from the adapter options (0x70/71) and improved fork's commands.
    constexpr uint8_t GET_INFO = 0x90;
    constexpr uint8_t GET_SETTINGS = 0x91;
    constexpr uint8_t SET_SETTINGS = 0x92;
    constexpr uint8_t PREVIEW = 0x93;
    constexpr uint8_t version = 1;
    constexpr uint8_t status_rgb = 1;
    constexpr uint8_t usb_preview = 2;
    constexpr size_t settings_size = 10;
    constexpr size_t preview_size = 4;
    static_assert(sizeof(rgb_status::Settings) == settings_size);
    constexpr bool decode(const uint8_t* p, size_t n, rgb_status::Settings& out) {
        if (!p || n != settings_size) return false;
        rgb_status::Settings s{p[0], {p[1],p[2],p[3]}, p[4],p[5],p[6],p[7],p[8],p[9]};
        if (!rgb_status::valid(s)) return false;
        out = s;
        return true;
    }
    constexpr bool valid_preview(const uint8_t* p, size_t n) {
        return p && n == preview_size && p[0] <= 1;
    }
}
#endif
