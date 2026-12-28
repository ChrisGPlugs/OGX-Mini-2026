#pragma once
#include <cstdint>

namespace task_timing {
constexpr uint64_t after_ms(uint64_t now, uint32_t delay_ms) {
    return now + uint64_t(delay_ms) * 1000;
}
constexpr uint64_t next_repeating(uint64_t scheduled, uint64_t now, uint32_t interval_ms) {
    const uint64_t period = uint64_t(interval_ms) * 1000;
    if (!period || scheduled > now) return scheduled;
    // One callback for all missed periods; maintain phase, never return a past deadline.
    const uint64_t next = scheduled + period;
    if (next > now) return next;
    return scheduled + ((now - scheduled) / period + 1) * period;
}
constexpr uint64_t alarm_deadline(uint64_t target, uint64_t now) {
    // Hardware matches only the low 32 bits. Keep the compare in a safe
    // future window, including if a delayed IRQ already missed its deadline.
    constexpr uint64_t minimum_lead_us = 50;
    constexpr uint64_t maximum_lead_us = 0x7fffffff;
    if (target <= now + minimum_lead_us) return now + minimum_lead_us;
    if (target > now + maximum_lead_us) return now + maximum_lead_us;
    return target;
}
}
