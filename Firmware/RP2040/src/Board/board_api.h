#ifndef _OGXM_BOARD_API_H_
#define _OGXM_BOARD_API_H_

#include <cstdint>
#include <string>
#if defined(CONFIG_EN_RGB)
#include "Board/RgbStatus.h"
#endif

namespace board_api {
    void init_board();
    void init_bluetooth();
    void reboot();
    void set_led(bool state);
    uint32_t ms_since_boot();
#if defined(CONFIG_EN_RGB)
    void set_rgb_settings(rgb_status::Settings settings);
    rgb_status::Settings get_rgb_settings();
    void preview_rgb(bool active, rgb_status::Colour colour = {});
    void update_rgb_status(rgb_status::Mode mode);
    void poll_wired_rgb();
#if defined(CONFIG_EN_RGB_REMOTE)
    uint32_t get_remote_rgb();
#endif
#endif

    namespace usb {
        bool host_connected();
        void disconnect_all();
        /** True if TinyUSB host has at least one mounted gamepad driver (wired controller active). */
        bool host_any_pad_mounted();
    }
}

#endif // _OGXM_BOARD_API_H_