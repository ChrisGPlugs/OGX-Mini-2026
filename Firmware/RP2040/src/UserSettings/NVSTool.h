#ifndef _NVS_TOOL_H_
#define _NVS_TOOL_H_

#include <atomic>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>
#include <hardware/flash.h>
#include <hardware/sync.h>
#include <pico/flash.h>
#include <pico/mutex.h>
#include "SettingsFormat.h"

extern "C" char __flash_binary_end;

class NVSTool {
    using Header = settings_format::Header;
    using Entry = settings_format::Entry;
    static constexpr uint32_t bank_size = settings_format::bank_size;
    static constexpr uint32_t start = (PICO_FLASH_SIZE_BYTES) - settings_format::reserved_bytes;
    static_assert(FLASH_PAGE_SIZE == settings_format::page_size && bank_size % FLASH_SECTOR_SIZE == 0);
    static_assert((PICO_FLASH_SIZE_BYTES) >= settings_format::reserved_bytes);
public:
    static constexpr size_t KEY_LEN_MAX = sizeof(Entry::key);
    static constexpr size_t VALUE_LEN_MAX = sizeof(Entry::value);
    static constexpr uint32_t MAX_ENTRIES = settings_format::records;

    static NVSTool& get_instance() { static NVSTool instance; return instance; }
    static void finish_boot() { boot_.store(false, std::memory_order_release); }
    static void set_other_core_halted() { other_core_halted_.store(true, std::memory_order_release); }
    bool writable() const { return !blocked_; }

    bool read(const std::string& key, void* value, size_t len) {
        if (!valid_args(key, len) || !value) return false;
        Lock lock(nvs_mutex_);
        if (active_ < 0 || blocked_) return false;
        const Header h = header(active_);
        for (size_t i = 0; i < MAX_ENTRIES; ++i) {
            if (h.lengths[i] == len && settings_format::key_matches(entry(active_, i), key.data(), key.size())) {
                std::memcpy(value, entry(active_, i).value, len);
                return true;
            }
        }
        return false;
    }
    bool write(const std::string& key, const void* value, size_t len) {
        if (!valid_args(key, len) || !value) return false;
        Lock lock(nvs_mutex_);
        if (blocked_) return false;
        Header h = active_ < 0 ? identity() : header(active_);
        int slot = -1;
        for (size_t i = 0; i < MAX_ENTRIES; ++i) {
            if (!h.lengths[i]) { if (slot < 0) slot = int(i); continue; }
            if (active_ >= 0 && settings_format::key_matches(entry(active_, i), key.data(), key.size())) {
                slot = int(i);
                if (h.lengths[i] == len && !std::memcmp(entry(active_, i).value, value, len)) return true;
                break;
            }
        }
        if (slot < 0) return false;
        Entry replacement{};
        std::memcpy(replacement.key, key.data(), key.size());
        std::memcpy(replacement.value, value, len);
        h.lengths[slot] = static_cast<uint8_t>(len);
        return commit(h, slot, &replacement, false);
    }
    bool erase_all() {
        Lock lock(nvs_mutex_);
        if (blocked_) return false;
        Header h = identity();
        return commit(h, -1, nullptr, true);
    }
private:
    struct Lock {
        mutex_t& m;
        explicit Lock(mutex_t& v): m(v) { mutex_enter_blocking(&m); }
        ~Lock() { mutex_exit(&m); }
    };
    mutex_t nvs_mutex_;
    int active_ = -1;
    bool blocked_ = false;
    static inline std::atomic<bool> boot_{true}, other_core_halted_{false};
    static const uint8_t* bank(int n) {
        return reinterpret_cast<const uint8_t*>(XIP_BASE + start + uint32_t(n) * bank_size);
    }
    static Header header(int n) { Header h; std::memcpy(&h, bank(n), sizeof(h)); return h; }
    static Entry entry(int n, size_t i) {
        Entry e; std::memcpy(&e, bank(n) + (i + 1) * FLASH_PAGE_SIZE, sizeof(e)); return e;
    }
    static Header identity() {
        Header h{};
        h.magic = settings_format::magic; h.schema = settings_format::schema;
        static_assert(sizeof("OGX-Mini") <= sizeof(h.project));
        static_assert(sizeof(OGXM_SETTINGS_FORK_ID) <= sizeof(h.fork));
        static_assert(sizeof(OGXM_SETTINGS_REPO_ID) <= sizeof(h.repository));
        static_assert(sizeof(FIRMWARE_VERSION) <= sizeof(h.version));
        static_assert(sizeof(OGXM_SETTINGS_BUILD_ID) <= sizeof(h.build));
        std::memcpy(h.project, "OGX-Mini", sizeof("OGX-Mini"));
        std::memcpy(h.fork, OGXM_SETTINGS_FORK_ID, sizeof(OGXM_SETTINGS_FORK_ID));
        std::memcpy(h.repository, OGXM_SETTINGS_REPO_ID, sizeof(OGXM_SETTINGS_REPO_ID));
        std::memcpy(h.version, FIRMWARE_VERSION, sizeof(FIRMWARE_VERSION));
        std::memcpy(h.build, OGXM_SETTINGS_BUILD_ID, sizeof(OGXM_SETTINGS_BUILD_ID));
        return h;
    }
    NVSTool() {
        mutex_init(&nvs_mutex_);
        // Verify the actual linked image before reading or modifying reserved flash.
        if (reinterpret_cast<uintptr_t>(&__flash_binary_end) > uintptr_t(XIP_BASE) + start) {
            blocked_ = true; std::printf("Settings: firmware overlaps reserved flash; read-only\n"); return;
        }
        const Header expected = identity();
        bool occupied = false;
        for (int n = 0; n < 2; ++n) {
            const Header h = header(n);
            if (settings_format::erased(bank(n), bank_size)) continue;
            occupied = true;
            // A valid header from another schema/fork is never silently overwritten.
            if ((settings_format::header_valid(h) &&
                (h.schema != expected.schema || !settings_format::same_identity(h, expected))) ||
                (!settings_format::erased(&h, sizeof(h)) && h.magic != expected.magic)) {
                blocked_ = true; continue;
            }
            if (!settings_format::payload_valid(h, bank(n) + FLASH_PAGE_SIZE)) continue;
            if (active_ < 0 || settings_format::newer(h.generation, header(active_).generation)) active_ = n;
        }
        // If neither copy validates, preserve the evidence rather than guessing.
        if (active_ < 0 && occupied) blocked_ = true;
        std::printf("Settings: %s (schema %lu, bank %d)\n", blocked_ ? "incompatible/corrupt; read-only defaults" :
                    (active_ < 0 ? "fresh defaults; legacy untouched" : "validated"), (unsigned long)expected.schema, active_);
    }
    static bool valid_args(const std::string& key, size_t len) {
        return !key.empty() && key.size() < KEY_LEN_MAX && key.find('\0') == std::string::npos &&
               len > 0 && len <= VALUE_LEN_MAX && key != "INVALID";
    }
    template <typename Fn> static bool run_flash_op(Fn fn) {
        if (boot_.load(std::memory_order_acquire) || other_core_halted_.load(std::memory_order_acquire)) {
            const uint32_t irq = save_and_disable_interrupts();
            fn(); restore_interrupts(irq); return true;
        }
        // Never fall back to IRQ-only while Core1 may be executing from XIP.
        return flash_safe_execute([](void* p) { (*static_cast<Fn*>(p))(); }, &fn, 500) == PICO_OK;
    }
    bool commit(Header& h, int slot, const Entry* replacement, bool clear) {
        const int target = active_ == 0 ? 1 : 0;
        const uint32_t offset = start + uint32_t(target) * bank_size;
        const Header current_identity = identity();
        std::memcpy(h.version, current_identity.version, sizeof(h.version));
        std::memcpy(h.build, current_identity.build, sizeof(h.build));
        h.generation = active_ < 0 ? 1 : header(active_).generation + 1;
        Entry blank; std::memset(&blank, 0xff, sizeof(blank));
        auto get_page = [&](size_t i) -> Entry {
            if (int(i) == slot) return *replacement;
            if (!clear && active_ >= 0 && h.lengths[i]) return entry(active_, i);
            return blank;
        };
        uint32_t crc = 0xffffffffu;
        for (size_t i = 0; i < MAX_ENTRIES; ++i) {
            const Entry e = get_page(i);
            crc = settings_format::crc_update(crc, &e, sizeof(e));
        }
        h.payload_crc = ~crc;
        h.header_crc = settings_format::crc(&h, offsetof(Header, header_crc));
        if (!run_flash_op([&]() {
            flash_range_erase(offset, bank_size);
            for (size_t i = 0; i < MAX_ENTRIES; ++i) {
                if (!h.lengths[i]) continue;
                const Entry e = get_page(i);
                flash_range_program(offset + (i + 1) * FLASH_PAGE_SIZE,
                                    reinterpret_cast<const uint8_t*>(&e), sizeof(e));
            }
            // Header is the commit marker; the previous bank remains untouched.
            flash_range_program(offset, reinterpret_cast<const uint8_t*>(&h), sizeof(h));
        })) return false;
        const Header written = header(target);
        if (std::memcmp(&h, &written, sizeof(h)) ||
            !settings_format::payload_valid(written, bank(target) + FLASH_PAGE_SIZE)) return false;
        active_ = target;
        return true;
    }
};
#endif
