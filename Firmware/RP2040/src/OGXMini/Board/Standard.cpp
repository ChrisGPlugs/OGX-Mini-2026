#include "Board/Config.h"
#include "OGXMini/Board/Standard.h"
#if ((OGXM_BOARD == PI_PICO) || (OGXM_BOARD == RP2040_ZERO) || (OGXM_BOARD == ADAFRUIT_FEATHER) || (OGXM_BOARD == RP2350_USB_A) || (OGXM_BOARD == RP2350_ZERO) || (OGXM_BOARD == RP2040_XIAO) || (OGXM_BOARD == OGX_LIVE))

#include <pico/multicore.h>
#include <pico/time.h>
#include <atomic>
#if (OGXM_BOARD == RP2350_USB_A)
#include <hardware/gpio.h>
#include <hardware/sync.h>
#include <hardware/timer.h>
#include "Diagnostics/Diagnostics.h"
#include "USBHost/PioHostRecoveryPolicy.h"
extern "C" {
void ogxm_pio_set_timer_owned(bool owned);
void ogxm_pio_host_tick(void);
bool ogxm_pio_release_host(void);
}
#endif

#include "tusb.h"
#include "bsp/board_api.h"
#include "pio_usb.h"

#include "USBHost/HostManager.h"
#include "USBHost/GPIOHost/GPIOHost.h"
#include "USBDevice/DeviceManager.h"
#include "USBDevice/DeviceDriver/DeviceDriverTypes.h"
#include "USBDevice/DeviceDriver/PS1PS2/psx_simulator.h"
#include "USBDevice/DeviceDriver/GameCube/gc_simulator.h"
#include "USBDevice/DeviceDriver/Dreamcast/Dreamcast.h"
#include "USBDevice/DeviceDriver/N64/N64.h"
#include "TaskQueue/TaskQueue.h"
#include "Gamepad/Gamepad.h"
#include "UserSettings/UserSettings.h"
#include "Diagnostics/DiagnosticsBoard.h"
#include "Board/board_api.h"
#include "Board/board_api_private/board_api_private.h"
#include "Board/ogxm_log.h"

constexpr uint32_t FEEDBACK_DELAY_MS = 200;

Gamepad _gamepads[MAX_GAMEPADS];

static repeating_timer_t s_pio_usb_sof_timer;
static bool s_pio_usb_sof_hw_timer = false;
#if (OGXM_BOARD == RP2350_USB_A)
static absolute_time_t s_pio_next_frame;
static alarm_pool_t* s_pio_owner_pool = nullptr;
#endif
/** Set during intentional mode-change reboot so host_mounted(false) does not queue a second teardown. */
static std::atomic<bool> s_driver_reboot_pending{false};
/** Debounce transient PIO USB umount before tearing down the USB device stack. */
static std::atomic<bool> s_host_teardown_scheduled{false};
constexpr uint32_t HOST_UNMOUNT_DEBOUNCE_MS = 1500;

static void pio_usb_sof_timer_stop() {
    if (!s_pio_usb_sof_hw_timer) {
        return;
    }
    cancel_repeating_timer(&s_pio_usb_sof_timer);
    s_pio_usb_sof_hw_timer = false;
#if (OGXM_BOARD == RP2350_USB_A)
    ogxm_pio_set_timer_owned(false);
#endif
}

static bool pio_usb_sof_timer_cb(repeating_timer_t* rt) {
    (void)rt;
#if (OGXM_BOARD == RP2350_USB_A)
    ogxm_pio_host_tick();
#else
    pio_usb_host_frame();
#endif
    return true;
}

static void pio_usb_sof_timer_start() {
    if (s_pio_usb_sof_hw_timer) {
        return;
    }
#if (OGXM_BOARD == RP2350_USB_A)
    // SDK's default alarm pool normally belongs to Core0, even when the
    // timer is created by Core1. TaskQueue uses alarms 0 and 1; the PIO USB
    // library normally uses 2 and the SDK default pool uses 3. Create a
    // dedicated pool on the actual host-owning core, once per boot.
    if (!s_pio_owner_pool && !hardware_alarm_is_claimed(2)) {
        s_pio_owner_pool = alarm_pool_create(2, 1);
    }
    ogxm_pio_set_timer_owned(true);
    if (s_pio_owner_pool && alarm_pool_add_repeating_timer_us(s_pio_owner_pool,
            -1000, pio_usb_sof_timer_cb, nullptr, &s_pio_usb_sof_timer)) {
        s_pio_usb_sof_hw_timer = true;
    } else {
        ogxm_pio_set_timer_owned(false);
        s_pio_next_frame = get_absolute_time();
    }
#else
    if (add_repeating_timer_us(-1000, pio_usb_sof_timer_cb, nullptr, &s_pio_usb_sof_timer)) {
        s_pio_usb_sof_hw_timer = true;
    }
#endif
}

/** PIO USB has no hardware SOF; run pio_usb_host_frame() at ~1 kHz or IN/OUT transfers stall. */
static void pio_usb_sof_service_due_frames() {
    if (s_pio_usb_sof_hw_timer) {
        return;
    }
#if (OGXM_BOARD == RP2350_USB_A)
    const absolute_time_t now = get_absolute_time();
    if (absolute_time_diff_us(s_pio_next_frame, now) >= 0) {
        ogxm_pio_host_tick();
        s_pio_next_frame = delayed_by_us(now, 1000);
    }
#else
    static absolute_time_t next_pio_frame;
    static bool next_inited = false;
    if (!next_inited) {
        next_pio_frame = get_absolute_time();
        next_inited = true;
    }
    absolute_time_t now = get_absolute_time();
    while (absolute_time_diff_us(next_pio_frame, now) >= 0) {
        pio_usb_host_frame();
        next_pio_frame = delayed_by_us(next_pio_frame, 1000);
        now = get_absolute_time();
    }
#endif
}

#if (OGXM_BOARD == RP2350_USB_A)
// Adapt the stable-line startup idea from felipearmat/OGX-Mini-improved.
// Only sample GPIO before PIO owns the USB pins; never infer detach from
// line levels during active transfers. Keep WebApp/Core0 work serviced.
static void wait_for_host_attach(bool service_core0) {
    constexpr uint32_t stable_ms = 40;
    uint32_t high_since = 0;
    bool high_seen = false;
    while (true) {
        if (service_core0) {
            TaskQueue::Core0::process_tasks();
        }
        const uint32_t now = board_api::ms_since_boot();
        if (gpio_get(PIO_USB_DP_PIN) || gpio_get(PIO_USB_DP_PIN + 1)) {
            if (!high_seen) {
                high_seen = true;
                high_since = now;
            } else if (now - high_since >= stable_ms) {
                diag::event(now, "USB host attach stable 40ms");
                return;
            }
        } else {
            high_seen = false;
        }
        sleep_ms(5);
    }
}

// IRQ/task producers run on the host-owning core. Defer diagnostic formatting
// until after tuh_task(); never enter the diagnostics mutex from the SOF IRQ.
struct PioTraceRecord {
    uint32_t ms;
    uint8_t kind, a, b, c;
};
static constexpr uint8_t PIO_TRACE_CAPACITY = 32;
static PioTraceRecord s_pio_trace[PIO_TRACE_CAPACITY];
static uint8_t s_trace_read = 0, s_trace_write = 0;
static uint32_t s_trace_dropped = 0;
static PioHostRecoveryPolicy s_recovery;
static PioHostTransferRecoveryPolicy s_transfer_recovery;

// These observers run in the TinyUSB host task, not in the SOF IRQ.
extern "C" void ogxm_gip_transfer_observe(uint8_t addr, uint8_t instance, bool failed) {
    s_transfer_recovery.observe(addr, instance, board_api::ms_since_boot(), failed);
}
extern "C" void ogxm_gip_transfer_unmount(uint8_t addr, uint8_t instance) {
    s_transfer_recovery.unmount(addr, instance);
}
static bool s_recovery_host_alive = false;
static uint32_t s_protocol_last_sample_ms = 0;

// A short owner-core IRQ-off copy; JSON formatting happens only on export.
// Never take the diagnostics lock from a PIO frame interrupt.
static void sample_pio_protocol(bool force = false) {
    const uint32_t now = board_api::ms_since_boot();
    if (!force && now - s_protocol_last_sample_ms < 1000) return;
    ogxm_pio_protocol_stats_t stats{};
    ogxm_pio_protocol_snapshot(&stats);
    if (stats.host_starts == 0) return; // host not initialised
    s_protocol_last_sample_ms = now;
    diag::pio_protocol_sample(now, stats);
}

extern "C" void ogxm_pio_trace(uint8_t kind, uint8_t a, uint8_t b, uint8_t c) {
    const uint32_t irq = save_and_disable_interrupts();
    const uint8_t next = (s_trace_write + 1) % PIO_TRACE_CAPACITY;
    if (next != s_trace_read) {
        s_pio_trace[s_trace_write] = {board_api::ms_since_boot(), kind, a, b, c};
        s_trace_write = next;
    } else {
        ++s_trace_dropped;
    }
    restore_interrupts(irq);
}

static void drain_pio_trace() {
    while (true) {
        const uint32_t irq = save_and_disable_interrupts();
        if (s_trace_read == s_trace_write) {
            const uint32_t dropped = s_trace_dropped;
            s_trace_dropped = 0;
            restore_interrupts(irq);
            if (dropped) diag::event(board_api::ms_since_boot(), "PIO trace dropped %lu",
                static_cast<unsigned long>(dropped));
            return;
        }
        const PioTraceRecord r = s_pio_trace[s_trace_read];
        s_trace_read = (s_trace_read + 1) % PIO_TRACE_CAPACITY;
        restore_interrupts(irq);
        switch (r.kind) {
            case 1:
                s_recovery.attach(r.ms);
                diag::event(r.ms, "PIO attach port %u line %u", unsigned(r.a), unsigned(r.b));
                break;
            case 2:
                s_recovery.remove();
                diag::event(r.ms, "PIO detach port %u", unsigned(r.a));
                break;
            case 3: diag::event(r.ms, "PIO bus reset start %u", unsigned(r.a)); break;
            case 4: diag::event(r.ms, "PIO bus reset end %u", unsigned(r.a)); break;
            case 5:
                diag::event(r.ms, "USB enum addr %u step %u result %u",
                    unsigned(r.a), unsigned(r.b), unsigned(r.c));
                break;
            case 6:
                diag::event(r.ms, "PIO EP open addr %u ep %02x type %u",
                    unsigned(r.a), unsigned(r.b), unsigned(r.c));
                break;
            case 7:
                diag::event(r.ms, "PIO EP close addr %u ep %02x",
                    unsigned(r.a), unsigned(r.b));
                break;
            default: break;
        }
    }
}

static bool any_configured_host_device() {
    if (!tuh_inited()) return false;
    for (unsigned addr = 1; addr <= CFG_TUH_DEVICE_MAX + CFG_TUH_HUB; ++addr) {
        if (tuh_mounted(static_cast<uint8_t>(addr))) return true;
    }
    return false;
}
#endif

static void configure_pio_usb_host() {
    pio_usb_configuration_t pio_cfg = PIO_USB_CONFIG;
    pio_cfg.skip_alarm_pool = true;
    tuh_configure(BOARD_TUH_RHPORT, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);
}

static void pio_usb_host_loop_tick() {
    pio_usb_sof_service_due_frames();
    tuh_task();
#if (OGXM_BOARD == RP2350_USB_A)
    drain_pio_trace();
#endif
}

#if (OGXM_BOARD == RP2350_USB_A)
static bool start_recovery_host() {
    configure_pio_usb_host();
    board_api_usbh::suspend_line_irq();
    const bool ok = tuh_init(BOARD_TUH_RHPORT);
    diag::event(board_api::ms_since_boot(), "USB host init %s", ok ? "OK" : "failed");
    if (ok) {
        pio_usb_sof_timer_start();
        diag::event(board_api::ms_since_boot(), "USB SOF %s", s_pio_usb_sof_hw_timer ? "timer" : "loop");
    }
    return ok;
}

static void poll_pio_host_recovery(HostManager& manager) {
    drain_pio_trace();
    if (!s_recovery_host_alive || s_driver_reboot_pending.load()) return;
    sample_pio_protocol();
    const uint32_t now = board_api::ms_since_boot();
    if (manager.any_mounted() || any_configured_host_device()) {
        if (s_recovery.waiting || s_recovery.retries)
            diag::event(now, "PIO configuration reached");
        s_recovery.configured();
        // Never restart a shared host for one failed controller in a multi-pad build.
        if (MAX_GAMEPADS != 1 || !manager.any_mounted() ||
            !s_transfer_recovery.due(now)) return;
        if (!tuh_mounted(s_transfer_recovery.addr)) {
            s_transfer_recovery.clear();
            return;
        }
        const unsigned addr = s_transfer_recovery.addr;
        const unsigned failures = s_transfer_recovery.failures;
        if (!s_transfer_recovery.begin_retry(now)) {
            diag::event(now, "GIP transfer recovery limit reached");
            return;
        }
        diag::event(now, "GIP %u stale IN (%u failures)", addr, failures);
        diag::event(now, "PIO transfer recovery attempt %u/2", unsigned(s_transfer_recovery.retries));
    } else {
        s_transfer_recovery.clear();
        if (!s_recovery.due(now)) return;
        if (!s_recovery.begin_retry(now)) {
            diag::event(now, "PIO recovery limit reached");
            return;
        }
        diag::event(now, "PIO recovery attempt %u/2", unsigned(s_recovery.retries));
    }
    // Same owner core, outside TinyUSB callbacks. Only an enumeration
    // timeout or sustained failed configured GIP IN transactions can reach here.
    // A quietly idle controller never qualifies.
    sample_pio_protocol(true);
    pio_usb_sof_timer_stop();
    if (!tuh_deinit(BOARD_TUH_RHPORT) || !ogxm_pio_release_host()) {
        diag::event(board_api::ms_since_boot(), "PIO recovery release failed");
        s_recovery_host_alive = false;
        return;
    }
    diag::event(board_api::ms_since_boot(), "PIO DMA and SM released");
    sleep_ms(50);
    // Wait for stable idle while PIO is not driving the bus, but don't block
    // indefinitely if the user unplugged during recovery.
    uint32_t wait_start = board_api::ms_since_boot();
    uint32_t high_start = wait_start;
    bool high = false, stable = false;
    while (board_api::ms_since_boot() - wait_start < 250) {
        const uint32_t t = board_api::ms_since_boot();
        if (gpio_get(PIO_USB_DP_PIN) || gpio_get(PIO_USB_DP_PIN + 1)) {
            if (!high) { high = true; high_start = t; }
            if (t - high_start >= 40) { stable = true; break; }
        } else {
            high = false;
        }
        sleep_ms(5);
    }
    s_recovery_host_alive = start_recovery_host();
    if (s_recovery_host_alive && stable) {
        s_recovery.attach(board_api::ms_since_boot());
    } else {
        s_recovery.remove(); // no device: wait for a future real attach
    }
}
#endif

namespace board_api_usbh {

void stop_pio_usb_host() {
    pio_usb_sof_timer_stop();
    multicore_reset_core1();
    sleep_ms(50);
    (void)tuh_deinit(BOARD_TUH_RHPORT);
    for (int i = 0; i < 20; ++i) {
        tuh_task();
        sleep_ms(1);
    }
    enable_host_line_irq_monitoring();
}

bool sof_timer_active() {
    return s_pio_usb_sof_hw_timer;
}

} // namespace board_api_usbh

void core1_task() {
    /* Let Core0 park this core while it writes flash (UserSettings/NVSTool.h). Without it, a
     * settings write ran with only Core0's interrupts off while this core kept executing from
     * flash, which could hang it. */
    multicore_lockout_victim_init();
    HostManager& host_manager = HostManager::get_instance();
    host_manager.initialize(_gamepads);

    //Pico-PIO-USB will not reliably detect a hot plug on some boards,
    //monitor and init host stack after connection
#if (OGXM_BOARD == RP2350_USB_A)
    wait_for_host_attach(false);
#else
    while(!board_api::usb::host_connected()) {
        sleep_ms(100);
    }
#endif

#if (OGXM_BOARD == RP2350_USB_A)
    s_recovery_host_alive = start_recovery_host();
    if (s_recovery_host_alive) s_recovery.attach(board_api::ms_since_boot());
#else
    configure_pio_usb_host();
    board_api_usbh::suspend_line_irq();
    tuh_init(BOARD_TUH_RHPORT);
    pio_usb_sof_timer_start();
#endif

    uint32_t tid_feedback = TaskQueue::Core1::get_new_task_id();
    TaskQueue::Core1::queue_delayed_task(tid_feedback, FEEDBACK_DELAY_MS, true,
    [&host_manager] {
        host_manager.send_feedback();
    });

    while (true) {
#if (OGXM_BOARD == RP2350_USB_A)
        if (!s_recovery_host_alive) {
            sleep_ms(100);
            continue;
        }
#endif
        pio_usb_sof_service_due_frames();
        TaskQueue::Core1::process_tasks();
        tuh_task();
#if (OGXM_BOARD == RP2350_USB_A)
        poll_pio_host_recovery(host_manager);
#endif
    }
}

void set_gp_check_timer(uint32_t task_id) {
#if !defined(CONFIG_OGXM_FIXED_DRIVER) || defined(CONFIG_OGXM_FIXED_DRIVER_ALLOW_COMBOS)
    UserSettings& user_settings = UserSettings::get_instance();

    TaskQueue::Core0::queue_delayed_task(task_id, UserSettings::GP_CHECK_DELAY_MS, true,
    [&user_settings] {
        // Check for input source change (Start+Select when in PS1PS2/GAMECUBE mode)
        if (user_settings.check_for_input_source_change(_gamepads[0])) {
            // No reboot; input source stored
        }
        // Check gamepad inputs for button combo to change usb device driver
        else if (user_settings.check_for_driver_change(_gamepads[0])) {
            OGXM_LOG("Driver change detected, storing new driver.\n");
            s_driver_reboot_pending = true;
            user_settings.store_driver_type(user_settings.get_current_driver());
        }
    });
#else
    (void)task_id;  // Fixed output, combos disabled
#endif
}

//Called by tusb host so we know to connect or disconnect usb
void standard::host_mounted(bool host_mounted) {
    static std::atomic<bool> tud_is_inited = false;
    board_api::set_led(host_mounted);

#if (OGXM_BOARD == RP2350_USB_A)
    // Diagnostic behavior: keep the host and console USB device alive for a
    // normal unplug/replug. Intentional mode changes still save and reboot.
    if (!host_mounted) {
        diag::event(board_api::ms_since_boot(), "USB last pad removed; host stays up");
        return;
    }
#endif

    DeviceDriverType dt = DeviceManager::get_instance().get_driver_type();
    if (dt == DeviceDriverType::PS1PS2 || dt == DeviceDriverType::GAMECUBE || dt == DeviceDriverType::DREAMCAST) {
        return;
    }

    if (!host_mounted && tud_is_inited.load() && !s_driver_reboot_pending.load()) {
        if (!s_host_teardown_scheduled.exchange(true)) {
            TaskQueue::Core0::queue_delayed_task(
                TaskQueue::Core0::get_new_task_id(),
                HOST_UNMOUNT_DEBOUNCE_MS,
                false,
                []() {
                    s_host_teardown_scheduled.store(false);
                    if (s_driver_reboot_pending.load()) {
                        return;
                    }
                    if (HostManager::get_instance().any_mounted()) {
                        return;
                    }
                    OGXM_LOG("USB disconnected, rebooting.\n");
                    board_api::usb::disconnect_all();
                    board_api::reboot();
                });
        }
    } else if (host_mounted) {
        s_host_teardown_scheduled.store(false);
        if (!tud_is_inited.load()) {
            TaskQueue::Core0::queue_task([]() {
                tud_init(BOARD_TUD_RHPORT);
                tud_is_inited.store(true);
            });
        }
    }
}

void standard::initialize() {
    diag::set_latency_gamepad(&_gamepads[0]);  // input-to-use latency in the diagnostics
    board_api::init_board();

    UserSettings& user_settings = UserSettings::get_instance();
    user_settings.initialize_flash();
#if defined(CONFIG_EN_RGB)
    user_settings.load_rgb_colour();
#endif

    for (uint8_t i = 0; i < MAX_GAMEPADS; ++i) {
        _gamepads[i].set_profile(user_settings.get_profile_by_index(i), user_settings.get_current_driver());
    }

    DeviceManager::get_instance().initialize_driver(user_settings.get_current_driver(), _gamepads);
}

void standard::run() {
#if defined(CONFIG_EN_RGB)
    UserSettings::get_instance().start_rgb_service(_gamepads[0]);
#endif

    DeviceDriverType current_driver = UserSettings::get_instance().get_current_driver();
    const bool gpio_device_mode = (current_driver == DeviceDriverType::PS1PS2 || current_driver == DeviceDriverType::GAMECUBE || current_driver == DeviceDriverType::DREAMCAST);

    if (gpio_device_mode) {
        HostManager& host_manager = HostManager::get_instance();
        host_manager.initialize(_gamepads);

#if (OGXM_BOARD == RP2350_USB_A)
        wait_for_host_attach(true);
#else
        while (!board_api::usb::host_connected()) {
            TaskQueue::Core0::process_tasks();
#if defined(CONFIG_EN_RGB)
            sleep_ms(25); // service 100 ms heartbeat during startup wait
#else
            sleep_ms(100);
#endif
        }
#endif

        configure_pio_usb_host();
        board_api_usbh::suspend_line_irq();
        tuh_init(BOARD_TUH_RHPORT);
        pio_usb_sof_timer_start();
#if (OGXM_BOARD == RP2350_USB_A)
        diag::event(board_api::ms_since_boot(), "USB GPIO mode host started");
#endif

        uint32_t tid_feedback = TaskQueue::Core0::get_new_task_id();
        TaskQueue::Core0::queue_delayed_task(tid_feedback, FEEDBACK_DELAY_MS, true, [&host_manager]() {
            host_manager.send_feedback();
        });

        HostInputSource input_src = UserSettings::get_instance().get_input_source();
        if (current_driver == DeviceDriverType::DREAMCAST) {
            dreamcast_set_core1_device_mode(input_src != HostInputSource::DREAMCAST_GPIO);
        }
        multicore_reset_core1();
        if (current_driver == DeviceDriverType::PS1PS2) {
            multicore_launch_core1(psx_device_main);
        } else if (current_driver == DeviceDriverType::GAMECUBE) {
            multicore_launch_core1(gamecube_core1_entry);
        } else if (current_driver == DeviceDriverType::N64) {
            multicore_launch_core1(n64_core1_entry);
        } else {
            multicore_launch_core1(dreamcast_core1_entry);
        }
        if (input_src == HostInputSource::PSX_GPIO) {
            GPIOHost::psx_host_init(0, 20, 19);
        } else if (input_src == HostInputSource::GAMECUBE_GPIO) {
            GPIOHost::joybus_host_init(0, 19);
        }
        if (input_src == HostInputSource::DREAMCAST_GPIO) {
            GPIOHost::dreamcast_host_init(1, 0, 10, -1);
        }
        if (input_src == HostInputSource::N64_GPIO) {
            GPIOHost::n64_host_init(0, 19);
        }
        /* Present as USB device to console immediately so PS2/GC/Dreamcast see the adapter at boot
         * (host_mounted() returns early for these drivers and never calls tud_init). */
        tud_init(BOARD_TUD_RHPORT);
    } else {
        multicore_reset_core1();
        multicore_launch_core1(core1_task);

        if (current_driver != DeviceDriverType::WEBAPP) {
            while (!tud_inited()) {
                TaskQueue::Core0::process_tasks();
#if defined(CONFIG_EN_RGB)
                sleep_ms(25); // service 100 ms heartbeat during startup wait
#else
                sleep_ms(100);
#endif
            }
        } else {
            host_mounted(true);
        }

        /* GPIO input when output is USB (e.g. real PS1/PS2/GC controller → Switch/Xbox/DInput) */
        HostInputSource input_src = UserSettings::get_instance().get_input_source();
        if (input_src == HostInputSource::PSX_GPIO) {
            GPIOHost::psx_host_init(0, 20, 19);
        } else if (input_src == HostInputSource::GAMECUBE_GPIO) {
            GPIOHost::joybus_host_init(0, 19);
        } else if (input_src == HostInputSource::N64_GPIO) {
            GPIOHost::n64_host_init(0, 19);
        }
    }

    uint32_t tid_gp_check = TaskQueue::Core0::get_new_task_id();
    set_gp_check_timer(tid_gp_check);

    DeviceDriver* device_driver = DeviceManager::get_instance().get_driver();

    while (true) {
        TaskQueue::Core0::process_tasks();
        if (gpio_device_mode) {
            pio_usb_host_loop_tick();
            tud_task();
            HostInputSource input_src = UserSettings::get_instance().get_input_source();
            if (input_src == HostInputSource::PSX_GPIO) {
                GPIOHost::psx_host_poll(_gamepads[0]);
            } else if (input_src == HostInputSource::GAMECUBE_GPIO) {
                GPIOHost::joybus_host_poll(_gamepads[0]);
            } else if (input_src == HostInputSource::DREAMCAST_GPIO) {
                GPIOHost::dreamcast_host_poll(_gamepads[0]);
            } else if (input_src == HostInputSource::N64_GPIO) {
                GPIOHost::n64_host_poll(_gamepads[0]);
            }
        } else {
            tud_task();
            HostInputSource input_src = UserSettings::get_instance().get_input_source();
            if (input_src == HostInputSource::PSX_GPIO) {
                GPIOHost::psx_host_poll(_gamepads[0]);
            } else if (input_src == HostInputSource::GAMECUBE_GPIO) {
                GPIOHost::joybus_host_poll(_gamepads[0]);
            } else if (input_src == HostInputSource::DREAMCAST_GPIO) {
                GPIOHost::dreamcast_host_poll(_gamepads[0]);
            } else if (input_src == HostInputSource::N64_GPIO) {
                GPIOHost::n64_host_poll(_gamepads[0]);
            }
        }
        for (uint8_t i = 0; i < MAX_GAMEPADS; ++i) {
            device_driver->process(i, _gamepads[i]);
        }
#if MAIN_LOOP_DELAY_US > 0
        sleep_us(MAIN_LOOP_DELAY_US);
#endif
    }
}

// #else // OGXM_BOARD == PI_PICO || ... || RP2354

// void standard::host_mounted(bool host_mounted) {}
// void standard::initialize() {}
// void standard::run() {}

#endif // PI_PICO || RP2040_ZERO || ADAFRUIT_FEATHER || RP2350_USB_A || RP2350_ZERO || RP2040_XIAO