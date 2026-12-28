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
