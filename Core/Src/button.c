#include "button.h"

#define BTN_SCAN_PERIOD_MS     10U
#define BTN_HOLD_THRESHOLD     (1000U / BTN_SCAN_PERIOD_MS)
#define BTN_DEBOUNCE_MASK      0x03U   /* 2 consecutive identical samples = 20ms */
#define BTN_ACTIVE_LEVEL       GPIO_PIN_RESET

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} BtnHwPin_t;

typedef struct {
    uint8_t  shift_hist;
    uint8_t  stable_pressed;
    uint8_t  press_event;
    uint8_t  hold_active;
    uint16_t hold_ticks;
} BtnChannel_t;

static const BtnHwPin_t kBtnPinMap[BTN_TOTAL] = {
    [BTN_MODE] = { BTN_0_GPIO_Port, BTN_0_Pin },
    [BTN_NEXT] = { BTN_1_GPIO_Port, BTN_1_Pin },
    [BTN_INC]  = { BTN_2_GPIO_Port, BTN_2_Pin },
    [BTN_DEC]  = { BTN_3_GPIO_Port, BTN_3_Pin }
};

static BtnChannel_t g_btn[BTN_TOTAL];

void btn_init(void) {
    for (uint8_t i = 0U; i < BTN_TOTAL; i++) {
        g_btn[i].shift_hist     = 0xFFU;
        g_btn[i].stable_pressed = 0U;
        g_btn[i].press_event    = 0U;
        g_btn[i].hold_active    = 0U;
        g_btn[i].hold_ticks     = 0U;
    }
}

void btn_scan_task(void) {
    for (uint8_t i = 0U; i < BTN_TOTAL; i++) {
        uint8_t raw_high = (HAL_GPIO_ReadPin(kBtnPinMap[i].port, kBtnPinMap[i].pin) != BTN_ACTIVE_LEVEL) ? 1U : 0U;
        g_btn[i].shift_hist = (uint8_t)((g_btn[i].shift_hist << 1) | raw_high);

        uint8_t window = g_btn[i].shift_hist & BTN_DEBOUNCE_MASK;
        if (window == 0x00U) {
            /* Confirmed pressed */
            if (!g_btn[i].stable_pressed) {
                g_btn[i].stable_pressed = 1U;
                g_btn[i].press_event    = 1U;
                g_btn[i].hold_ticks     = 0U;
                g_btn[i].hold_active    = 0U;
            } else if (g_btn[i].hold_ticks < BTN_HOLD_THRESHOLD) {
                g_btn[i].hold_ticks++;
                if (g_btn[i].hold_ticks >= BTN_HOLD_THRESHOLD) {
                    g_btn[i].hold_active = 1U;
                }
            }
        } else if (window == BTN_DEBOUNCE_MASK) {
            /* Confirmed released */
            g_btn[i].stable_pressed = 0U;
            g_btn[i].hold_ticks     = 0U;
            g_btn[i].hold_active    = 0U;
        }
    }
}

uint8_t btn_consume_press(BtnId_t id) {
    if (id >= BTN_TOTAL) {
        return 0U;
    }
    if (g_btn[id].press_event) {
        g_btn[id].press_event = 0U;
        return 1U;
    }
    return 0U;
}

uint8_t btn_is_held_1s(BtnId_t id) {
    if (id >= BTN_TOTAL) {
        return 0U;
    }
    return g_btn[id].hold_active;
}
