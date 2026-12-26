#include "TaskQueue/TaskQueue.h"
#include "TaskQueue/TaskTiming.h"

TaskQueue::TaskQueue(CoreNum core_num)
{
    alarm_num_ = (core_num == CoreNum::Core0) ? 0 : 1;
#if defined(OGXM_BOARD_USES_PICO_W_FIRMWARE)
    alarm_num_ += 1;  // BTStack uses alarm 0; Pico W path offsets Core1 timer
#endif

    hw_set_bits(&timer_hw->inte, 1u << alarm_num_);

    irq_set_exclusive_handler(
        TIMER_IRQ(alarm_num_), 
        (core_num == CoreNum::Core0) ? timer_irq_wrapper_c0 : timer_irq_wrapper_c1);

    irq_set_enabled(TIMER_IRQ(alarm_num_), true);
}

uint32_t TaskQueue::get_new_task_id()
{
    return new_task_id_++;
}

bool TaskQueue::queue_delayed_task(uint32_t task_id, uint32_t delay_ms, bool repeating, const std::function<void()>& function)
{
    uint32_t irq_state = spin_lock_blocking(spinlock_delayed_);
    for (const auto& task : task_queue_delayed_) 
    {
        if (task.task_id == task_id)
        {
            spin_unlock(spinlock_delayed_, irq_state);
            return false;
        }
    }

    hw_set_bits(&timer_hw->inte, 1u << alarm_num_);

    // Use the same full-width clock for creating and checking deadlines.
    uint64_t target_time = task_timing::after_ms(get_time_64_us(), delay_ms);

    for (auto& task : task_queue_delayed_) 
    {
        if (!task.function) 
        {
            task.target_time = target_time;
            task.interval_ms = repeating ? delay_ms : 0;
            task.function = function;
            task.task_id = task_id;

            arm_next_target_unsafe();

            spin_unlock(spinlock_delayed_, irq_state);
            return true;
        }
    }

    spin_unlock(spinlock_delayed_, irq_state);
    return false;
}

void TaskQueue::cancel_delayed_task(uint32_t task_id)
{
    uint32_t irq_state = spin_lock_blocking(spinlock_delayed_);
    bool found = false;

    for (auto& task : task_queue_delayed_) 
    {
        if (task.task_id == task_id) 
        {
            task.function = nullptr;
            task.task_id = 0;
            task.interval_ms = 0;
            found = true;
        }
    }

    if (!found)
    {
        spin_unlock(spinlock_delayed_, irq_state);
        return;
    }

    hw_set_bits(&timer_hw->inte, 1u << alarm_num_);

    arm_next_target_unsafe();
    
    spin_unlock(spinlock_delayed_, irq_state);
}

bool TaskQueue::queue_task(const std::function<void()>& function)
{
    uint32_t irq_state = spin_lock_blocking(spinlock_queue_);
    for (auto& task : task_queue_)
    {
        if (!task.function)
        {
            task.function = function;
            spin_unlock(spinlock_queue_, irq_state);
            return true;
        }
    }
    spin_unlock(spinlock_queue_, irq_state);
    return false;
}

void TaskQueue::process_tasks()
{
    uint32_t irq_state = spin_lock_blocking(spinlock_queue_);
    for (auto& task : task_queue_)
    {
        if (task.function)
        {
            auto function = task.function;
            task.function = nullptr;
            spin_unlock(spinlock_queue_, irq_state);

            function();

            irq_state = spin_lock_blocking(spinlock_queue_);
        }
        else
        {
            break; //No more tasks
        }
    }
    spin_unlock(spinlock_queue_, irq_state);
}

uint64_t TaskQueue::get_time_64_us()
{
    // SDK's high-low-high read is race-safe even across timer rollover.
    return timer_time_us_64(timer_hw);
}

void TaskQueue::arm_next_target_unsafe()
{
    const uint32_t mask = 1u << alarm_num_;
    // W1C: disarm any superseded one-shot and acknowledge stale requests.
    timer_hw->armed = mask;
    timer_hw->intr = mask;
    hw_clear_bits(&timer_hw->intf, mask);
    if (suspended_) return;
    const int64_t next = get_next_target_time_unsafe(task_queue_delayed_);
    if (next < 0) return;

    const uint64_t now = get_time_64_us();
    const uint64_t deadline = task_timing::alarm_deadline(static_cast<uint64_t>(next), now);
    timer_hw->alarm[alarm_num_] = static_cast<uint32_t>(deadline);

    // If the target passed while programming the compare register, explicitly
    // request the IRQ. Otherwise a missed low-word match can wait a full wrap.
    if (get_time_64_us() >= deadline)
    {
        timer_hw->armed = mask;
        hw_set_bits(&timer_hw->intf, mask);
    }
}

void TaskQueue::timer_irq_handler()
{
    uint32_t irq_state = spin_lock_blocking(spinlock_delayed_);
    timer_hw->intr = 1u << alarm_num_;
    hw_clear_bits(&timer_hw->intf, 1u << alarm_num_);
    const uint64_t now = get_time_64_us();
    if (suspended_)
    {
        spin_unlock(spinlock_delayed_, irq_state);
        return;
    }

    for (auto& task : task_queue_delayed_) 
    {
        if (task.function && task.target_time <= now) 
        {
            auto function = task.function;
            if (task.interval_ms) 
            {
                // Coalesce missed periods rather than rearming an elapsed deadline.
                task.target_time = task_timing::next_repeating(task.target_time, now, task.interval_ms);
            } 
            else 
            {
                task.function = nullptr;
                task.task_id = 0;
            }

            spin_unlock(spinlock_delayed_, irq_state);
            queue_task(function);
            irq_state = spin_lock_blocking(spinlock_delayed_);
        }
    }

    arm_next_target_unsafe();

    spin_unlock(spinlock_delayed_, irq_state);
}

void TaskQueue::suspend_delayed_tasks()
{
    get_core0().suspend_delayed();
#if !defined(OGXM_BOARD_USES_PICO_W_FIRMWARE)
    get_core1().suspend_delayed();
#endif
}

void TaskQueue::resume_delayed_tasks()
{
    get_core0().resume_delayed();
#if !defined(OGXM_BOARD_USES_PICO_W_FIRMWARE)
    get_core1().resume_delayed();
#endif
}

void TaskQueue::suspend_delayed()
{
    uint32_t irq_state = spin_lock_blocking(spinlock_delayed_);
    if (suspended_)
    {
        spin_unlock(spinlock_delayed_, irq_state);
        return;
    }
    suspended_time_ = get_time_64_us();
    suspended_ = true;
    arm_next_target_unsafe();
    spin_unlock(spinlock_delayed_, irq_state);
}

void TaskQueue::resume_delayed()
{
    uint32_t irq_state = spin_lock_blocking(spinlock_delayed_);
    if (!suspended_)
    {
        spin_unlock(spinlock_delayed_, irq_state);
        return;
    }

    uint64_t now = get_time_64_us();
    uint64_t elapsed_time = now - suspended_time_;

    for (auto& task : task_queue_delayed_) 
    {
        if (task.function) 
        {
            task.target_time = std::max(task.target_time + elapsed_time, now + 10);
        }
    }
    suspended_ = false;
    arm_next_target_unsafe();
    spin_unlock(spinlock_delayed_, irq_state);
}
