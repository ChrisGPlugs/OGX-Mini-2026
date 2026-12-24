#include <pico/stdlib.h>
#include <atomic>
#include <pico/mutex.h>
#include <pico/multicore.h>
#include <pico/platform.h>
#include <hardware/clocks.h>
#include <hardware/timer.h>
#include <hardware/watchdog.h>

#include "tusb.h"

#if defined(CONFIG_EN_USB_HOST)
#include "pio_usb.h"
#endif

#include "Board/Config.h"
#include "UserSettings/NVSTool.h"
#include "Board/board_api.h"
#include "Board/ogxm_log.h"
#include "Board/board_api_private/board_api_private.h"
#include "TaskQueue/TaskQueue.h"

static constexpr uint32_t DISCONNECT_WATCHDOG_MS = 5000;

#if defined(CONFIG_EN_USB_HOST)
#include "USBHost/HostManager.h"
#endif

extern "C" {

// TUSB_OPT_TIME_CALLBACK=1: TinyUSB expects the platform to supply millis; the SDK helper may
// not be linked in this configuration. Used by our tusb_time_delay_ms_api override and TinyUSB.
uint32_t tusb_time_millis_api(void) {
    return time_us_32() / 1000u;
}

// Overrides TinyUSB's weak default (busy-wait on millis only). With PIO USB host and
// skip_alarm_pool there is no hardware 1 kHz SOF interrupt — pio_usb_host_frame() must run
// about once per millisecond. Enumeration calls tusb_time_delay_ms_api() for 50+ ms resets
// from inside tuh_task(); without servicing PIO here, SOFs stop and control transfers fail
// ("Enumeration attempt N" retries, controller never works).
void tusb_time_delay_ms_api(uint32_t ms) {
    const uint32_t start = tusb_time_millis_api();
    while ((tusb_time_millis_api() - start) < ms) {
#if defined(CONFIG_EN_USB_HOST)
        pio_usb_host_frame();
        const uint32_t now = tusb_time_millis_api();
        while (tusb_time_millis_api() == now) {
            tight_loop_contents();
        }
#endif
    }
}

} // extern "C"

namespace board_api {

mutex_t gpio_mutex_;

#if defined(CONFIG_EN_RGB)
static rgb_status::Settings rgb_settings; // guarded by gpio_mutex_
static rgb_status::Colour rgb_preview{};
static uint32_t rgb_preview_since = 0;
static bool rgb_preview_active = false;
static std::atomic<bool> rgb_wired_connected{false};
static rgb_status::Animation rgb_animation;
static bool rgb_managed = false; // guarded by gpio_mutex_
static rgb_status::Colour rgb_last{128, 0, 0}; // same as driver initialization
#if defined(CONFIG_EN_RGB_REMOTE)
// Core1's I2C IRQ must never acquire a mutex held by Core0.
static std::atomic<uint32_t> rgb_remote{0};
uint32_t get_remote_rgb() { return rgb_remote.load(std::memory_order_relaxed); }
#endif
static void write_rgb(rgb_status::Colour c) {
#if defined(CONFIG_EN_RGB_REMOTE)
    rgb_remote.store(uint32_t(c.r) | (uint32_t(c.g) << 8) | (uint32_t(c.b) << 16), std::memory_order_relaxed);
#else
    if (!(c == rgb_last) && board_api_rgb::set_led) {
        board_api_rgb::set_led(c.r, c.g, c.b);
        rgb_last = c;
    }
#endif
}
void set_rgb_settings(rgb_status::Settings settings) {
    if (!rgb_status::valid(settings)) return;
    mutex_enter_blocking(&gpio_mutex_);
    rgb_settings = settings;
    rgb_preview_active = false;
    mutex_exit(&gpio_mutex_);
}
rgb_status::Settings get_rgb_settings() {
    mutex_enter_blocking(&gpio_mutex_);
    const auto settings = rgb_settings;
    mutex_exit(&gpio_mutex_);
    return settings;
}
void preview_rgb(bool active, rgb_status::Colour colour) {
    mutex_enter_blocking(&gpio_mutex_);
    rgb_preview_active = active;
    rgb_preview = colour;
    rgb_preview_since = ms_since_boot();
    mutex_exit(&gpio_mutex_);
}

void update_rgb_status(rgb_status::Mode mode) {
    mutex_enter_blocking(&gpio_mutex_);
    rgb_managed = true;
    const uint32_t now = ms_since_boot();
    const auto normal = rgb_animation.update(mode, now, rgb_settings);
    if (rgb_preview_active && now - rgb_preview_since >= 2000) rgb_preview_active = false;
    write_rgb(rgb_preview_active ? rgb_status::scale(rgb_preview, rgb_settings.connected_percent) : normal);
    mutex_exit(&gpio_mutex_);
}

void poll_wired_rgb() {
    static bool waiting = false;
    static uint32_t waiting_since = 0;
    const uint32_t now = ms_since_boot();
    if (rgb_wired_connected.load()) {
        waiting = false;
        update_rgb_status(rgb_status::Mode::Connected);
    } else {
        if (!waiting) { waiting = true; waiting_since = now; }
        update_rgb_status(now - waiting_since >= rgb_status::idle_ms
            ? rgb_status::Mode::Heartbeat : rgb_status::Mode::Searching);
    }
}
#endif

bool usb::host_connected() {
    if (board_api_usbh::host_connected) {
        return board_api_usbh::host_connected();
    }
    return false;
}

bool usb::host_any_pad_mounted() {
#if defined(CONFIG_EN_USB_HOST)
    return HostManager::get_instance().any_mounted();
#else
    return false;
#endif
}

//Only call this from core0
void usb::disconnect_all() {
    OGXM_LOG("Disconnecting USB and resetting Core1\n");

    /* Every caller writes flash and reboots right after this. If anything below
     * hangs, the watchdog reboots the board instead of leaving it frozen (USB alive, BT dead). */
    watchdog_enable(DISCONNECT_WATCHDOG_MS, true);

    TaskQueue::suspend_delayed_tasks();

    /* Park Core1 in RAM (it only stops with interrupts enabled, so it holds no
     * spinlock) before stop_pio_usb_host() / multicore_reset_core1(). Force-resetting it while
     * it owned a shared lock (e.g. timer / alarm pool) made the next sleep_ms() on Core0 wait
     * forever: the combo was detected but the mode was never saved. */
    if (multicore_lockout_victim_is_initialized(1)) {
        (void)multicore_lockout_start_timeout_us(500 * 1000);
    }
#if defined(CONFIG_EN_USB_HOST)
    /*
     * stop_pio_usb_host may be a weak empty stub (default) or a strong board
     * override (Standard / PicoW). Do NOT use `if (stop_pio_usb_host)` — a weak
     * stub still has a non-null address, so Core1 was never reset on Pico W/2W
     * and NVS flash during mode switch hung under live BT/XIP.
     */
    board_api_usbh::stop_pio_usb_host();
#endif
    /* Always halt Core1 before flash/reboot (BT / host / GPIO simulators). */
    multicore_reset_core1();
    /* The NVS writes that follow must not wait for a lockout of the halted core. */
    NVSTool::set_other_core_halted();
    sleep_ms(500);
    tud_disconnect();
    sleep_ms(500);
}

// If using PicoW, only use this method from the core running btstack and after you've called init_bluetooth
void set_led(bool state) {
    mutex_enter_blocking(&gpio_mutex_);

    if (board_api_led::set_led) {
        board_api_led::set_led(state);
    }
    if (board_api_bt::set_led) {
        board_api_bt::set_led(state);
    }
#if defined(CONFIG_EN_RGB)
#if defined(CONFIG_EN_BLUETOOTH)
    // The Bluepad32 timer owns animated RGB. Wii's legacy LED callbacks use this
    // fallback until a status animation is started.
    if (!rgb_managed) {
        write_rgb(rgb_status::render(state ? rgb_status::Mode::Connected : rgb_status::Mode::Searching, 0, rgb_settings));
    }
#else
    rgb_wired_connected.store(state);
#endif
#endif

    mutex_exit(&gpio_mutex_);
}

void reboot() {
    OGXM_LOG("Rebooting\n");
    /* Watchdog reset is reliable from either core (BT runs on Core1). */
    watchdog_reboot(0, 0, 0);
    while (1) {
        tight_loop_contents();
    }
}

uint32_t ms_since_boot() {
    return to_ms_since_boot(get_absolute_time());
}

//Call after board is initialized
void init_bluetooth() {
    if (board_api_bt::init) {
        board_api_bt::init();
    }
}

//Call on core0 before any other method
void init_board() {
    if (!set_sys_clock_khz(SYSCLOCK_KHZ, true)) {
        if (!set_sys_clock_khz((SYSCLOCK_KHZ / 2), true)) {
            panic("Failed to set sys clock");
        }
    }

    stdio_init_all();

    if (!mutex_is_initialized(&gpio_mutex_)) {
        mutex_init(&gpio_mutex_); 
        mutex_enter_blocking(&gpio_mutex_);

        if (ogxm_log::init) {
            ogxm_log::init();
        }
        if (board_api_led::init) {
            board_api_led::init();
        }
        if (board_api_rgb::init) {
            board_api_rgb::init();
        }
        if (board_api_usbh::init) {
            board_api_usbh::init();
        }

        mutex_exit(&gpio_mutex_);
    }
    OGXM_LOG("Board initialized\n");
}

} // namespace board_api
