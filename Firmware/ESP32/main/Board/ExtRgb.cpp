#include "Board/ExtRgb.h"
#if defined(OGXM_DYNAMIGHT_DVD_DONGLE)
#include <driver/rmt.h>
#include <esp_log.h>

namespace ext_rgb {
    namespace {
        constexpr rmt_channel_t channel = RMT_CHANNEL_0;
        bool ready = false;
        uint32_t shown = 0xffffffff;
    }
    void initialize() {
        // ESP32-WROOM-32; with APB at 80 MHz, divider 2 gives 25 ns ticks.
        rmt_config_t cfg = RMT_DEFAULT_CONFIG_TX(GPIO_NUM_4, channel);
        cfg.clk_div = 2;
        cfg.tx_config.idle_output_en = true;
        cfg.tx_config.idle_level = RMT_IDLE_LEVEL_LOW;
        if (rmt_config(&cfg) != ESP_OK || rmt_driver_install(channel, 0, 0) != ESP_OK) {
            ESP_LOGE("RGB", "RMT unavailable");
            return;
        }
        ready = true;
        set(0, 0, 0);
    }
    void set(uint8_t r, uint8_t g, uint8_t b) {
        if (!ready) return;
        const uint32_t colour = (uint32_t(g) << 16) | (uint32_t(r) << 8) | b;
        if (shown == colour) return;
        rmt_item32_t items[25]{};
        for (unsigned i = 0; i < 24; ++i) {
            const bool bit = (colour >> (23 - i)) & 1;
            items[i].level0 = 1;
            items[i].duration0 = bit ? 32 : 16;
            items[i].level1 = 0;
            items[i].duration1 = bit ? 18 : 34;
        }
        // > 80 us low latch before the next frame.
        items[24].duration0 = 4000;
        if (rmt_write_items(channel, items, 25, true) == ESP_OK) shown = colour;
    }
}
#else
namespace ext_rgb {
    void initialize() {}
    void set(uint8_t, uint8_t, uint8_t) {}
}
#endif
