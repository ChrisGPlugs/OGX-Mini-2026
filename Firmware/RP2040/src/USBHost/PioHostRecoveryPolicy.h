#pragma once
#include <cstdint>

// Two recovery attempts between successful configurations. A raw remove
// cancels the current deadline but cannot replenish the retry budget, since
// a failing device may produce repeated false attach/remove edges.
struct PioHostRecoveryPolicy {
    static constexpr uint32_t timeout_ms = 2500;
    static constexpr uint8_t max_retries = 2;
    uint32_t since = 0;
    uint8_t retries = 0;
    bool waiting = false;
    bool exhausted = false;

    void attach(uint32_t now) {
        since = now;
        waiting = true;
    }
    void remove() { waiting = false; }
    void configured() {
        waiting = false;
        retries = 0;
        exhausted = false;
    }
    bool due(uint32_t now) const {
        return waiting && !exhausted && now - since >= timeout_ms;
    }
    bool begin_retry(uint32_t now) {
        if (!due(now)) return false;
        if (retries >= max_retries) {
            exhausted = true;
            waiting = false;
            return false;
        }
        ++retries;
        since = now;
        return true;
    }
};

// Detect a configured GIP pipe that repeatedly fails real IN transfers.
// Idle/NAK is not a completed transfer failure. The streak must be
// continuous; a successful transaction or a closed interface clears it.
// Limit disruptive host restarts independently of enumeration retries.
struct PioHostTransferRecoveryPolicy {
    static constexpr uint32_t timeout_ms = 1000;
    static constexpr uint32_t max_gap_ms = 1500;
    static constexpr uint16_t min_failures = 8;
    static constexpr uint8_t max_retries = 2;
    uint32_t first_ms = 0, last_ms = 0;
    uint16_t failures = 0;
    uint8_t addr = 0, instance = 0, retries = 0;
    bool exhausted = false;

    void clear() { failures = 0; addr = 0; }
    void observe(uint8_t a, uint8_t i, uint32_t now, bool failed) {
        if (!failed) {
            if (a == addr && i == instance) clear();
            return;
        }
        if (a != addr || i != instance || !failures || now - last_ms > max_gap_ms) {
            addr = a;
            instance = i;
            first_ms = now;
            failures = 0;
        }
        last_ms = now;
        if (failures != UINT16_MAX) ++failures;
    }
    void unmount(uint8_t a, uint8_t i) {
        if (a == addr && i == instance) clear();
    }
    bool due(uint32_t now) const {
        return !exhausted && failures >= min_failures &&
            now - first_ms >= timeout_ms && now - last_ms <= max_gap_ms;
    }
    bool begin_retry(uint32_t now) {
        if (!due(now)) return false;
        if (retries >= max_retries) {
            exhausted = true;
            clear();
            return false;
        }
        ++retries;
        clear();
        return true;
    }
};
