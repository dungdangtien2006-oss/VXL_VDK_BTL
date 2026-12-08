#include "software_timer.h"

typedef struct {
    uint32_t ticks_left;
    uint8_t  expired;
    uint8_t  running;
} SwTimerSlot_t;

static SwTimerSlot_t g_timers[SW_TIMER_COUNT];

void sw_timer_init(void) {
    for (uint8_t i = 0U; i < SW_TIMER_COUNT; i++) {
        g_timers[i].ticks_left = 0U;
        g_timers[i].expired    = 0U;
        g_timers[i].running    = 0U;
    }
}

void sw_timer_start(SwTimerId_t id, uint32_t duration_ms) {
    if (id >= SW_TIMER_COUNT) {
        return;
    }
    uint32_t ticks = duration_ms / SW_TIMER_TICK_MS;
    g_timers[id].ticks_left = ticks;
    g_timers[id].expired    = (ticks == 0U) ? 1U : 0U;
    g_timers[id].running    = (ticks > 0U) ? 1U : 0U;
}

void sw_timer_stop(SwTimerId_t id) {
    if (id >= SW_TIMER_COUNT) {
        return;
    }
    g_timers[id].ticks_left = 0U;
    g_timers[id].expired    = 0U;
    g_timers[id].running    = 0U;
}

void sw_timer_tick_task(void) {
    for (uint8_t i = 0U; i < SW_TIMER_COUNT; i++) {
        if (!g_timers[i].running) {
            continue;
        }
        if (g_timers[i].ticks_left > 0U) {
            g_timers[i].ticks_left--;
        }
        if (g_timers[i].ticks_left == 0U) {
            g_timers[i].running = 0U;
            g_timers[i].expired = 1U;
        }
    }
}

uint8_t sw_timer_is_expired(SwTimerId_t id) {
    if (id >= SW_TIMER_COUNT) {
        return 0U;
    }
    return g_timers[id].expired;
}

uint32_t sw_timer_remaining_ms(SwTimerId_t id) {
    if (id >= SW_TIMER_COUNT) {
        return 0U;
    }
    return g_timers[id].ticks_left * SW_TIMER_TICK_MS;
}
