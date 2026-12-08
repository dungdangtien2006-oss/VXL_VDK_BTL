#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define SW_TIMER_TICK_MS 10U

typedef enum {
    SW_TIMER_TRAFFIC = 0,
    SW_TIMER_BLINK   = 1,
    SW_TIMER_AUX     = 2,
    SW_TIMER_COUNT   = 5
} SwTimerId_t;

void     sw_timer_init(void);
void     sw_timer_start(SwTimerId_t id, uint32_t duration_ms);
void     sw_timer_stop(SwTimerId_t id);
void     sw_timer_tick_task(void);
uint8_t  sw_timer_is_expired(SwTimerId_t id);
uint32_t sw_timer_remaining_ms(SwTimerId_t id);

#endif /* INC_SOFTWARE_TIMER_H_ */
