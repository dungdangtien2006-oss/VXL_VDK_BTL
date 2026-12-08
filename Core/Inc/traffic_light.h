#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include "main.h"
#include <stdint.h>

typedef enum {
    LANE_1 = 0,
    LANE_2 = 1,
    LANE_COUNT = 2
} RoadLane_t;

typedef enum {
    SIG_OFF = 0,
    SIG_AMBER,
    SIG_GREEN,
    SIG_RED,
    SIG_COLOR_COUNT
} SignalColor_t;

void tl_set_signal(RoadLane_t lane, SignalColor_t color);
void tl_set_pair(SignalColor_t lane1_color, SignalColor_t lane2_color);
void tl_all_off(void);

#endif /* INC_TRAFFIC_LIGHT_H_ */
