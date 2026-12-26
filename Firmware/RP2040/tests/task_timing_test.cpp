#include "../src/TaskQueue/TaskTiming.h"
#include <cassert>
#include <cstdio>
using namespace task_timing;
int main() {
    constexpr uint64_t wrap = UINT64_C(1) << 32;
    assert(after_ms(wrap - 25000, 50) == wrap + 25000);
    assert(after_ms(wrap + 500, 600) == wrap + 600500);
    assert(next_repeating(50000, 50000, 50) == 100000);
    assert(next_repeating(50000, 230000, 50) == 250000);
    assert(next_repeating(50000, 250000, 50) == 300000);
    assert(next_repeating(wrap - 25000, wrap + 80000, 50) == wrap + 125000);
    assert(alarm_deadline(100, 500000) == 500050);
    assert(alarm_deadline(wrap - 1, wrap - 10) == wrap + 40);
    assert(alarm_deadline(wrap + 100000, wrap) == wrap + 100000);
    assert(alarm_deadline(wrap * 3, wrap) == wrap + 0x7fffffff);
    std::puts("Task timing: overdue alarms, missed intervals and rollover OK");
}
