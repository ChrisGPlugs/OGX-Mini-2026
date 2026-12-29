#include "HybridInstaller/HybridInstaller.h"
#include "Board/Config.h"
#include "hybrid_payload.h"
#include "esp_loader.h"
#include "pi_pico_port.h"
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/watchdog.h"
#if defined(CONFIG_OGXM_HYBRID_AUTO_UPDATE)
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "hardware/regs/addressmap.h"
#endif
#include "tusb.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

extern "C" const uint8_t ogxm_hybrid_payload[HYBRID_IMAGE_SIZE];

#if defined(CONFIG_OGXM_HYBRID_AUTO_UPDATE)
extern "C" const uint8_t ogxm_hybrid_marker[FLASH_SECTOR_SIZE];
#endif

namespace {
bool selected = false;
bool automatic = false;
char status[160] = "Installer waiting\r\n";
uint32_t last_status = 0;
size_t status_offset = 0;
bool status_pending = true;
constexpr uint32_t block_size = 1024;
constexpr uint32_t boot_baud = 115200;
constexpr uint32_t flash_baud = 460800;
constexpr uint32_t expected_flash_size = 4u * 1024u * 1024u;
static_assert(HYBRID_IMAGE_SIZE % 4 == 0);

void poll_usb(bool force = false) {
    tud_task();
    const uint32_t now = to_ms_since_boot(get_absolute_time());
    // Repeat the latest status so attaching the terminal late is safe.
    if (force) { status_offset = 0; status_pending = true; }
    if (!tud_cdc_connected()) return;
    if (!status_pending && now - last_status >= 1000) {
        status_offset = 0;
        status_pending = true;
    }
    if (status_pending) {
        const size_t len = std::strlen(status);
        const size_t count = std::min<size_t>(len - status_offset, tud_cdc_write_available());
        if (count) {
            status_offset += tud_cdc_write(status + status_offset, count);
            tud_cdc_write_flush();
        }
        if (status_offset == len) {
            status_pending = false;
            last_status = now;
        }
    }
}

void message(const char* text) {
    std::snprintf(status, sizeof(status), "%s\r\n", text);
    poll_usb(true);
}

[[noreturn]] void finish(const char* text) {
    message(text);
    // No automatic retry, no normal boot after a failed or partial write.
    // Power-cycle or re-enter the installer/bridge to recover from failure.
    while (true) {
        poll_usb();
        sleep_ms(10);
    }
}

#if defined(CONFIG_OGXM_HYBRID_AUTO_UPDATE)
// The marker is in its own sector of the installed UF2, not in settings.
// UF2 installation resets it to pending; the updater only clears four bytes
// after a verified target image. Never erase this sector from running firmware.
constexpr size_t completion_offset = 40;
const volatile uint8_t* marker_bytes() { return ogxm_hybrid_marker; }

bool marker_valid() {
    const auto* marker = marker_bytes();
    constexpr char magic[] = "OGXMARK1";
    constexpr char digest[] = HYBRID_IMAGE_MD5;
    for (size_t i = 0; i < 8; ++i)
        if (marker[i] != static_cast<uint8_t>(magic[i])) return false;
    for (size_t i = 0; i < 32; ++i)
        if (marker[i + 8] != static_cast<uint8_t>(digest[i])) return false;
    return true;
}
bool marker_done() {
    if (!marker_valid()) return false;
    const auto* marker = marker_bytes();
    for (size_t i = 0; i < 4; ++i)
        if (marker[completion_offset + i] != 0) return false;
    return true;
}

bool mark_done() {
    if (!marker_valid()) return false;
    if (marker_done()) return true;
    const uintptr_t address = reinterpret_cast<uintptr_t>(ogxm_hybrid_marker);
    if (address < XIP_BASE || (address - XIP_BASE) % FLASH_SECTOR_SIZE != 0 ||
        address - XIP_BASE > PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE)
        return false;
    alignas(4) uint8_t page[FLASH_PAGE_SIZE];
    const auto* marker = marker_bytes();
    for (size_t i = 0; i < sizeof(page); ++i) page[i] = marker[i];
    std::memset(page + completion_offset, 0, 4);
    // The installer runs before the hybrid board launches Core1. Stop local
    // interrupts during the SDK's RAM-resident flash programming call.
    const uint32_t irq = save_and_disable_interrupts();
    flash_range_program(static_cast<uint32_t>(address - XIP_BASE), page, sizeof(page));
    restore_interrupts(irq);
    return marker_done();
}
#endif

[[noreturn]] void success(const char* text) {
#if defined(CONFIG_OGXM_HYBRID_AUTO_UPDATE)
    if (!mark_done()) finish("FAIL: ESP32 verified but RP2040 completion marker could not be saved.");
#endif
    message(text);
    // Leave CDC status available for at least three seconds with MODESEL
    // continuously released. A held confirmation button (or switch bounce)
    // must not select the UART bridge/installer when the RP2040 restarts.
    auto released_since = get_absolute_time();
    for (;;) {
        if (!gpio_get(MODE_SEL_PIN)) {
            released_since = get_absolute_time();
        } else if (absolute_time_diff_us(released_since, get_absolute_time()) >= 3000000) {
            break;
        }
        poll_usb();
        sleep_ms(10);
    }
    // Core1 has not started; normal board initialization on reboot selects
    // the saved output mode and resets the ESP32 with its BOOT pin high.
    watchdog_reboot(0, 0, 0);
    while (true) tight_loop_contents();
}

[[noreturn]] void fail(const char* stage, esp_loader_error_t err) {
    char line[144];
    std::snprintf(line, sizeof(line), "FAIL: %s (ESP loader error %d). Power-cycle and retry or use manual bridge.",
                  stage, static_cast<int>(err));
    finish(line);
}

bool flash_capacity_valid(uint32_t capacity) {
    return capacity == expected_flash_size && capacity > HYBRID_IMAGE_SIZE;
}

void connect_and_validate() {
    esp_loader_connect_args_t args = ESP_LOADER_CONNECT_DEFAULT();
    auto err = esp_loader_connect_with_stub(&args);
    if (err != ESP_LOADER_SUCCESS) fail("bootloader connection", err);
    if (esp_loader_get_target() != ESP32_CHIP)
        finish("FAIL: unexpected ESP chip. No flash write.");
    uint32_t capacity = 0;
    err = esp_loader_flash_detect_size(&capacity);
    if (err != ESP_LOADER_SUCCESS) fail("flash detection", err);
    if (!flash_capacity_valid(capacity))
        finish("FAIL: unsupported ESP32 flash capacity. No flash write.");
}

bool try_fast_link() {
    // Change the target stub first, then the RP2040 UART. A read-only flash
    // ID query demonstrates communication before any erase is allowed.
    if (esp_loader_change_transmission_rate_stub(boot_baud, flash_baud) != ESP_LOADER_SUCCESS)
        return false;
    if (loader_port_change_transmission_rate(flash_baud) != ESP_LOADER_SUCCESS)
        return false;
    uint32_t capacity = 0;
    return esp_loader_flash_detect_size(&capacity) == ESP_LOADER_SUCCESS &&
           flash_capacity_valid(capacity);
}

bool md5_result_valid(esp_loader_error_t err) {
    return err == ESP_LOADER_SUCCESS || err == ESP_LOADER_ERROR_INVALID_MD5;
}

esp_loader_error_t prepare_flash_link(const uint8_t* digest, uint32_t& active_baud) {
    message("Negotiating 460800 baud...");
    if (try_fast_link()) {
        message("Connected at 460800 baud. Checking existing image...");
        const auto err = esp_loader_flash_verify_known_md5(0, HYBRID_IMAGE_SIZE, digest);
        if (md5_result_valid(err)) {
            active_baud = flash_baud;
            return err;
        }
    }

    // A rejected/timed-out baud change may have succeeded on the target.
    // Reset the target and the library's stub state, return the host UART
    // to its original speed, then perform a completely fresh handshake.
    // No flash erase/write has occurred; do not use this fallback after erase.
    message("High-speed link failed. Reconnecting at 115200 baud...");
    esp_loader_reset_target();
    const auto err = loader_port_change_transmission_rate(boot_baud);
    if (err != ESP_LOADER_SUCCESS) fail("UART fallback", err);
    // Discard any boot messages left in the RX FIFO before ROM sync.
    while (uart_is_readable(uart0)) (void)uart_getc(uart0);
    connect_and_validate();
    active_baud = boot_baud;
    message("Connected at 115200 baud. Checking existing image...");
    return esp_loader_flash_verify_known_md5(0, HYBRID_IMAGE_SIZE, digest);
}

uint32_t crc32(const uint8_t* data, size_t size) {
    uint32_t crc = 0xffffffffu;
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

void confirm() {
    message("Installer armed. Release MODESEL, then hold it again for 1 second to program ESP32.");
    // A single sustained press during boot cannot authorize a write.
    while (!gpio_get(MODE_SEL_PIN)) { poll_usb(); sleep_ms(10); }
    for (;;) {
        if (gpio_get(MODE_SEL_PIN)) { poll_usb(); sleep_ms(10); continue; }
        const auto start = get_absolute_time();
        while (!gpio_get(MODE_SEL_PIN)) {
            poll_usb();
            if (absolute_time_diff_us(start, get_absolute_time()) >= 1000000) return;
            sleep_ms(10);
        }
    }
}
}

bool hybrid_installer::select(bool modesel_pressed) {
    if (!modesel_pressed) {
#if defined(CONFIG_OGXM_HYBRID_AUTO_UPDATE)
        automatic = !marker_done();
        selected = automatic;
        return selected;
#else
        return false;
#endif
    }
    const auto start = get_absolute_time();
    while (!gpio_get(MODE_SEL_PIN)) {
        if (absolute_time_diff_us(start, get_absolute_time()) >= 3000000) {
            selected = true;
            return true;
        }
        sleep_ms(10);
    }
    return false; // Short hold remains the manually controlled UART bridge.
}

bool hybrid_installer::active() { return selected; }

[[noreturn]] void hybrid_installer::run() {
    tud_init(BOARD_TUD_RHPORT);
    if (!automatic) confirm();
    else message("Automatic development installer: checking ESP32 image.");
    const auto install_started = get_absolute_time();
#if defined(CONFIG_OGXM_HYBRID_AUTO_UPDATE)
    if (!marker_valid()) finish("FAIL: invalid UF2 completion marker. No ESP32 flash write.");
#endif
    message("Checking embedded image...");
    if (crc32(ogxm_hybrid_payload, HYBRID_IMAGE_SIZE) != HYBRID_IMAGE_CRC32)
        finish("FAIL: embedded image CRC mismatch. No ESP32 flash write.");

    // Release the startup UART RX/TX mux on GPIO0/1 before routing UART0 to the configured board pins.
    gpio_set_function(0, GPIO_FUNC_NULL);
    gpio_set_function(1, GPIO_FUNC_NULL);
    const loader_pi_pico_config_t cfg = {
        .uart_inst = uart0,
        .baudrate = boot_baud,
        .uart_rx_pin_num = UART0_RX_PIN,
        .uart_tx_pin_num = UART0_TX_PIN,
        .reset_trigger_pin_num = ESP_RST_PIN,
        .boot_pin_num = ESP_PROG_PIN,
        .dont_initialize_peripheral = false,
    };
    auto err = loader_port_pi_pico_init(&cfg);
    if (err != ESP_LOADER_SUCCESS) fail("UART init", err);
    message("Connecting to ESP32 bootloader...");
    connect_and_validate();

    // Idempotent: negotiate and validate communication, then verify the
    // exact target region before allowing any erase/write.
    uint32_t active_baud = boot_baud;
    const auto* digest = reinterpret_cast<const uint8_t*>(HYBRID_IMAGE_MD5);
    err = prepare_flash_link(digest, active_baud);
    if (err == ESP_LOADER_SUCCESS)
        success("PASS: ESP32 image already matches. Release MODESEL; automatic reboot in 3 seconds.");
    if (err != ESP_LOADER_ERROR_INVALID_MD5) fail("pre-write verification", err);

    message("Erasing image sectors. Do not unplug.");
    err = esp_loader_flash_start(0, HYBRID_IMAGE_SIZE, block_size);
    if (err != ESP_LOADER_SUCCESS) fail("flash start", err);

    // Flash library pads the final block in-place: use a writable full block.
    uint8_t block[block_size];
    unsigned previous = 101;
    for (uint32_t offset = 0; offset < HYBRID_IMAGE_SIZE;) {
        const uint32_t count = std::min(block_size, HYBRID_IMAGE_SIZE - offset);
        std::memcpy(block, ogxm_hybrid_payload + offset, count);
        err = esp_loader_flash_write(block, count);
        if (err != ESP_LOADER_SUCCESS) fail("flash write", err);
        offset += count;
        const unsigned progress = offset * 100u / HYBRID_IMAGE_SIZE;
        if (progress != previous && (progress % 5 == 0 || progress == 100)) {
            std::snprintf(status, sizeof(status), "Programming ESP32: %u%% at %lu baud. Do not unplug.\r\n",
                          progress, static_cast<unsigned long>(active_baud));
            previous = progress;
            poll_usb(true);
        } else poll_usb();
    }

    message("Verifying programmed image...");
    err = esp_loader_flash_verify_known_md5(0, HYBRID_IMAGE_SIZE, digest);
    if (err != ESP_LOADER_SUCCESS) fail("post-write verification", err);
    err = esp_loader_flash_finish(false);
    if (err != ESP_LOADER_SUCCESS) fail("flash finish", err);
    const auto elapsed_ms = absolute_time_diff_us(install_started, get_absolute_time()) / 1000;
    char done[160];
    std::snprintf(done, sizeof(done),
                  "PASS: ESP32 verified at %lu baud in %lu.%lus. Release MODESEL; automatic reboot in 3 seconds.",
                  static_cast<unsigned long>(active_baud),
                  static_cast<unsigned long>(elapsed_ms / 1000),
                  static_cast<unsigned long>((elapsed_ms % 1000) / 100));
    success(done);
}
