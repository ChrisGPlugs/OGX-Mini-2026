#include "Board/Config.h"
#include "OGXMini/Board/ESP32_Bluepad32_I2C.h"
#if (OGXM_BOARD == ESP32_BLUEPAD32_I2C)

#include <cstring>
#include <atomic>
#include <pico/multicore.h>
#include <pico/i2c_slave.h>
#include <hardware/gpio.h>
#include <hardware/i2c.h>

#include "tusb.h"
#include "bsp/board_api.h"

#include "USBDevice/DeviceManager.h"
#include "UserSettings/UserSettings.h"
#include "Diagnostics/DiagnosticsBoard.h"
#include "Diagnostics/Diagnostics.h"
#include "Board/board_api.h"
#include "Board/esp32_api.h"
#if defined(CONFIG_OGXM_HYBRID_INSTALLER)
#include "HybridInstaller/HybridInstaller.h"
#endif
#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
#include "HybridModeWire.h"
#endif
#include "Gamepad/Gamepad.h"
#include "Gamepad/I2CWirePad.h"
#include "TaskQueue/TaskQueue.h"

enum class PacketID : uint8_t { 
    UNKNOWN = 0, 
    SET_PAD, 
    GET_PAD, 
    SET_DRIVER,
    RGB_STATUS = 4,
    DIAGNOSTICS = 5
#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
    , REQUEST_DRIVER = hybrid_mode::request_id, QUERY_DRIVER = hybrid_mode::query_id
#endif
};

#pragma pack(push, 1)
struct PacketIn {
    uint8_t             packet_len{sizeof(PacketIn)};
    PacketID            packet_id{PacketID::SET_PAD};
    uint8_t             index{0};
    DeviceDriverType    device_type{DeviceDriverType::NONE};
    I2CWirePadIn        pad_in{};
    uint8_t             reserved[5]{0};
};
static_assert(sizeof(PacketIn) == 32, "i2c_driver_esp::PacketIn size mismatch");

struct PacketOut {
    uint8_t         packet_len{sizeof(PacketOut)};
    PacketID        packet_id{PacketID::GET_PAD};
    uint8_t         index{0};
    Gamepad::PadOut pad_out{Gamepad::PadOut()};
    uint8_t         reserved[3]{0};
};
static_assert(sizeof(PacketOut) == 8, "i2c_driver_esp::PacketOut size mismatch");
#pragma pack(pop)

constexpr size_t  MAX_BUFFER_SIZE = std::max(sizeof(PacketOut), sizeof(PacketIn));
constexpr uint8_t I2C_ADDR = 0x01;

static Gamepad _gamepads[MAX_GAMEPADS];
static bool _uart_bridge_mode = false;
#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
// Core0 owns persistent mode. IRQ only publishes explicit requests; the
// boot mode is set before Core1 starts and stays fixed until reboot.
static std::atomic<uint32_t> pending_mode_request{0};
static DeviceDriverType boot_mode = DeviceDriverType::NONE;
#endif
#if defined(CONFIG_EN_RGB_REMOTE)
static std::atomic<bool> rgb_connected{false};
static std::atomic<uint32_t> rgb_last_status_ms{0};
// One producer (Core1 I2C IRQ), one consumer (Core0). No diagnostic JSON or
// event formatting inside the I2C IRQ; dropping telemetry never blocks input.
static hybrid_wire::Frame diag_queue[16];
static std::atomic<uint32_t> diag_head{0}, diag_tail{0};
static void enqueue_diagnostic(const PacketIn& packet) {
    const auto head = diag_head.load(std::memory_order_relaxed);
    const auto next = (head + 1) % 16;
    if (next == diag_tail.load(std::memory_order_acquire)) return;
    std::memcpy(&diag_queue[head], &packet, sizeof(packet));
    diag_head.store(next, std::memory_order_release);
}
static void poll_diagnostics(uint32_t now) {
    for (unsigned i = 0; i < 16; ++i) {
        const auto tail = diag_tail.load(std::memory_order_relaxed);
        if (tail == diag_head.load(std::memory_order_acquire)) break;
        const auto frame = diag_queue[tail];
        diag_tail.store((tail + 1) % 16, std::memory_order_release);
        diag::hybrid_frame(frame, now);
    }
}
#endif

static inline void slave_handler(i2c_inst_t *i2c, i2c_slave_event_t event) {
    static size_t count = 0;
    static PacketIn packet_in;
    static PacketOut packet_out;
#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
    static bool mode_query = false;
#else
    static DeviceDriverType current_device_type = 
        UserSettings::get_instance().get_current_driver();
#endif

    switch (event) {
        case I2C_SLAVE_RECEIVE:
            if (count < sizeof(PacketIn)) {
                reinterpret_cast<uint8_t*>(&packet_in)[count] = i2c_read_byte_raw(i2c);
                ++count;
            }
            break;
        case I2C_SLAVE_FINISH:
            if (count == 0) {
                break;
            }
#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
            mode_query = hybrid_mode::valid_command(static_cast<uint8_t>(packet_in.packet_id), hybrid_mode::query_id,
                count, packet_in.packet_len, packet_in.index);
#endif
            switch (packet_in.packet_id) {
                case PacketID::SET_PAD:
                    if (packet_in.index < MAX_GAMEPADS) {
                        _gamepads[packet_in.index].set_pad_in(i2c_pad_from_wire(packet_in.pad_in));
                    }
                    break;
#if defined(CONFIG_EN_RGB_REMOTE)
                case PacketID::DIAGNOSTICS:
                    if (count == sizeof(PacketIn) && packet_in.packet_len == sizeof(PacketIn))
                        enqueue_diagnostic(packet_in);
                    break;
                case PacketID::RGB_STATUS:
                    if (count == sizeof(PacketIn) && packet_in.packet_len == sizeof(PacketIn)) {
                        rgb_last_status_ms.store(board_api::ms_since_boot(), std::memory_order_relaxed);
                        rgb_connected.store(packet_in.pad_in.dpad == 1, std::memory_order_relaxed);
                    }
                    break;
#endif
#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
                case PacketID::SET_DRIVER:
                    // Ignore legacy periodic ESP32 announcements, including
                    // a newly programmed ESP32's default Xbox Original.
                    break;
                case PacketID::REQUEST_DRIVER:
                    if (hybrid_mode::valid_command(static_cast<uint8_t>(packet_in.packet_id), hybrid_mode::request_id,
                            count, packet_in.packet_len, packet_in.index) &&
                        packet_in.device_type != DeviceDriverType::NONE) {
                        pending_mode_request.store(static_cast<uint8_t>(packet_in.device_type), std::memory_order_release);
                    }
                    break;
#else
                case PacketID::SET_DRIVER:
                    if (packet_in.device_type != DeviceDriverType::NONE &&
                        packet_in.device_type != current_device_type) {
                        OGXM_LOG("I2C: Driver change detected.\n");
                        //Any writes to flash should be done on Core0
                        TaskQueue::Core0::queue_delayed_task(
                            TaskQueue::Core0::get_new_task_id(), 1000, false, 
                            [new_device_type = packet_in.device_type] { 
                                UserSettings::get_instance().store_driver_type(new_device_type);
                            }
                        );
                    }
                    break;
#endif
                default:
                    break;
            }
            count = 0;
            break;
        case I2C_SLAVE_REQUEST:
#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
            if (mode_query) {
                // Dedicated reply leaves RGB/rumble responses unmodified.
                PacketOut reply{};
                reply.packet_id = PacketID::QUERY_DRIVER;
                reply.reserved[0] = static_cast<uint8_t>(boot_mode);
                mode_query = false;
                i2c_write_raw_blocking(i2c, reinterpret_cast<const uint8_t*>(&reply), reply.packet_len);
                break;
            }
#endif
            if (packet_in.index < MAX_GAMEPADS) {
                packet_out.index = packet_in.index;
                packet_out.pad_out = _gamepads[packet_in.index].get_pad_out();
            }
#if defined(CONFIG_EN_RGB_REMOTE)
            {
                const uint32_t rgb = board_api::get_remote_rgb();
                packet_out.reserved[0] = uint8_t(rgb);
                packet_out.reserved[1] = uint8_t(rgb >> 8);
                packet_out.reserved[2] = uint8_t(rgb >> 16);
            }
#endif
            i2c_write_raw_blocking( i2c, 
                                    reinterpret_cast<const uint8_t*>(&packet_out), 
                                    packet_out.packet_len);
            break;
        default:
            break;
    }
}

static void core1_task() {
    /* Let Core0 park this core while it writes flash (UserSettings/NVSTool.h). Without it, a
     * settings write ran with only Core0's interrupts off while this core kept executing from
     * flash, which could hang it. */
    multicore_lockout_victim_init();
    i2c_init(I2C_PORT, I2C_BAUDRATE);

    gpio_init(I2C_SDA_PIN);
    gpio_init(I2C_SCL_PIN);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    i2c_slave_init(I2C_PORT, I2C_ADDR, &slave_handler);

    OGXM_LOG("I2C Driver initialized\n");

    while (true) {
        tight_loop_contents();
    }
}

void run_uart_bridge() {
    esp32_api::enter_programming_mode();

    OGXM_LOG("Entering UART Bridge mode\n");

    //Runs UART Bridge task, doesn't return unless programming is complete
    DeviceManager::get_instance().get_driver()->process(0, _gamepads[0]); 

    OGXM_LOG("Exiting UART Bridge mode\n");

    board_api::usb::disconnect_all(); 
    UserSettings::get_instance().write_datetime();
    board_api::reboot();
}

bool update_needed(UserSettings& user_settings) {
#if defined(OGXM_RETAIL)
    return !user_settings.verify_datetime();
#endif
    return false;
}

void esp32_bp32_i2c::initialize() {
    diag::set_latency_gamepad(&_gamepads[0]);  // input-to-use latency in the diagnostics
    board_api::init_board();
    esp32_api::init();

    UserSettings& user_settings = UserSettings::get_instance();
    user_settings.initialize_flash();
#if defined(CONFIG_EN_RGB_REMOTE)
    user_settings.load_rgb_colour();
#endif

    //MODE_SEL_PIN is used to determine if UART bridge should be run
    const bool modesel_pressed = esp32_api::uart_bridge_mode();
#if defined(CONFIG_OGXM_HYBRID_INSTALLER)
    hybrid_installer::select(modesel_pressed);
#endif
    _uart_bridge_mode = (modesel_pressed || update_needed(user_settings));
#if defined(CONFIG_OGXM_HYBRID_INSTALLER)
    _uart_bridge_mode = _uart_bridge_mode || hybrid_installer::active();
#endif

    DeviceDriverType driver_type = 
        _uart_bridge_mode ? 
            DeviceDriverType::UART_BRIDGE : user_settings.get_current_driver();

#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
    boot_mode = user_settings.get_current_driver();
#endif
    DeviceManager::get_instance().initialize_driver(driver_type, _gamepads);
}

void esp32_bp32_i2c::run() {
    if (_uart_bridge_mode) {
#if defined(CONFIG_OGXM_HYBRID_INSTALLER)
        if (hybrid_installer::active()) hybrid_installer::run();
#endif
        run_uart_bridge();
        return;
    }

    multicore_reset_core1();
    multicore_launch_core1(core1_task);

    esp32_api::reset();

    DeviceDriver* device_driver = DeviceManager::get_instance().get_driver();

    tud_init(BOARD_TUD_RHPORT);
#if defined(CONFIG_EN_RGB_REMOTE)
    // Core0 owns the animation and flash. All LED traffic is read by ESP32.
    uint32_t last_rgb_ms = 0;
#endif

    while (true) {
        TaskQueue::Core0::process_tasks();
#if defined(CONFIG_OGXM_DYNAMIGHT_DVD_DONGLE)
        const auto requested = static_cast<DeviceDriverType>(pending_mode_request.exchange(0, std::memory_order_acq_rel));
        auto& settings = UserSettings::get_instance();
        if (hybrid_mode::should_apply(static_cast<uint8_t>(requested), static_cast<uint8_t>(boot_mode),
                                      settings.is_valid_driver(requested))) {
            diag::event(board_api::ms_since_boot(), "explicit ESP32 mode request %u", static_cast<unsigned>(requested));
            settings.store_driver_type(requested);
        }
#endif
#if defined(CONFIG_EN_RGB_REMOTE)
        const uint32_t now = board_api::ms_since_boot();
        poll_diagnostics(now);
        if (now - last_rgb_ms >= rgb_status::poll_ms) {
            last_rgb_ms = now;
            const bool connected = rgb_connected.load(std::memory_order_relaxed) &&
                now - rgb_last_status_ms.load(std::memory_order_relaxed) < 1000;
            board_api::set_led(connected);
            if (connected) UserSettings::get_instance().check_rgb_colour_combo(_gamepads[0]);
            else {
                // Release the colour combo on disconnect without dispatching stale input.
                static Gamepad empty;
                UserSettings::get_instance().check_rgb_colour_combo(empty);
            }
            board_api::poll_wired_rgb();
        }
#endif

        for (uint8_t i = 0; i < MAX_GAMEPADS; ++i) {
            device_driver->process(i, _gamepads[i]);
            tud_task();
        }
        sleep_ms(1);
    }
}

// #else // OGXM_BOARD == ESP32_BLUEPAD32_I2C

// void esp32_bp32_i2c::initialize() {}
// void esp32_bp32_i2c::run() {}

#endif // OGXM_BOARD == ESP32_BLUEPAD32_I2C