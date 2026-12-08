#include "traffic_light.h"

typedef struct {
    GPIO_TypeDef *port_a;
    uint16_t      pin_a;
    GPIO_TypeDef *port_b;
    uint16_t      pin_b;
} LaneGpioDesc_t;

typedef struct {
    GPIO_PinState level_a;
    GPIO_PinState level_b;
} SignalCode_t;

static const LaneGpioDesc_t kLaneHardware[LANE_COUNT] = {
    [LANE_1] = { TL1_A_GPIO_Port, TL1_A_Pin, TL1_B_GPIO_Port, TL1_B_Pin },
    [LANE_2] = { TL2_A_GPIO_Port, TL2_A_Pin, TL2_B_GPIO_Port, TL2_B_Pin }
};

/* 2-bit encoding verified on hardware: 00=OFF, 01=AMBER, 10=GREEN, 11=RED */
static const SignalCode_t kSignalLUT[SIG_COLOR_COUNT] = {
    [SIG_OFF]   = { GPIO_PIN_RESET, GPIO_PIN_RESET },
    [SIG_AMBER] = { GPIO_PIN_RESET, GPIO_PIN_SET   },
    [SIG_GREEN] = { GPIO_PIN_SET,   GPIO_PIN_RESET },
    [SIG_RED]   = { GPIO_PIN_SET,   GPIO_PIN_SET   }
};

void tl_set_signal(RoadLane_t lane, SignalColor_t color) {
    if (lane >= LANE_COUNT || color >= SIG_COLOR_COUNT) {
        return;
    }
    const LaneGpioDesc_t *hw   = &kLaneHardware[lane];
    const SignalCode_t   *code = &kSignalLUT[color];

    HAL_GPIO_WritePin(hw->port_a, hw->pin_a, code->level_a);
    HAL_GPIO_WritePin(hw->port_b, hw->pin_b, code->level_b);
}

void tl_set_pair(SignalColor_t lane1_color, SignalColor_t lane2_color) {
    tl_set_signal(LANE_1, lane1_color);
    tl_set_signal(LANE_2, lane2_color);
}

void tl_all_off(void) {
    tl_set_pair(SIG_OFF, SIG_OFF);
}
