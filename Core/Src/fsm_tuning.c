#include "fsm_tuning.h"
#include "fsm_automatic.h"

typedef struct {
    SignalColor_t color;
    uint32_t      min_ms;
    uint32_t      max_ms;
    TuneTarget_t  next_target;
} TuneSpec_t;

static const TuneSpec_t kTuneTable[TUNE_TARGET_COUNT] = {
    [TUNE_RED]   = { SIG_RED,   MIN_RED_MS,   MAX_PHASE_MS, TUNE_AMBER },
    [TUNE_AMBER] = { SIG_AMBER, MIN_PHASE_MS, MAX_PHASE_MS, TUNE_GREEN },
    [TUNE_GREEN] = { SIG_GREEN, MIN_PHASE_MS, MAX_PHASE_MS, TUNE_RED   }
};

static uint8_t g_blink_on = 1U;

static uint32_t *get_config_field(TuneTarget_t target) {
    switch (target) {
        case TUNE_RED:   return &g_sys.cfg.red_ms;
        case TUNE_AMBER: return &g_sys.cfg.amber_ms;
        case TUNE_GREEN:
        default:         return &g_sys.cfg.green_ms;
    }
}

static void update_tuning_blink(SignalColor_t color) {
    if (sw_timer_is_expired(SW_TIMER_BLINK)) {
        g_blink_on = (uint8_t)!g_blink_on;
        sw_timer_start(SW_TIMER_BLINK, TUNE_BLINK_MS);
    }

    if (g_blink_on) {
        tl_set_pair(color, color);
    } else {
        tl_all_off();
    }
}

static void adjust_edit_value(int8_t dir, uint32_t min_ms, uint32_t max_ms) {
    if (dir > 0) {
        g_sys.edit_ms = (g_sys.edit_ms + TUNE_STEP_MS > max_ms)
                      ? min_ms
                      : (g_sys.edit_ms + TUNE_STEP_MS);
    } else if (dir < 0) {
        g_sys.edit_ms = (g_sys.edit_ms <= min_ms)
                      ? max_ms
                      : (g_sys.edit_ms - TUNE_STEP_MS);
    }
}

static void commit_and_validate_timings(void) {
    *get_config_field(g_sys.tune_target) = g_sys.edit_ms;

    /* Enforce safety invariant: T_RED = T_GREEN + T_AMBER */
    if (g_sys.cfg.red_ms != (g_sys.cfg.green_ms + g_sys.cfg.amber_ms)) {
        g_sys.cfg.red_ms = g_sys.cfg.green_ms + g_sys.cfg.amber_ms;
    }
}

void fsm_tuning_enter(void) {
    g_sys.mode        = MODE_TUNING;
    g_sys.tune_target = TUNE_RED;
    g_sys.edit_ms     = g_sys.cfg.red_ms;
    g_blink_on        = 1U;

    sw_timer_stop(SW_TIMER_TRAFFIC);
    sw_timer_start(SW_TIMER_BLINK, TUNE_BLINK_MS);
    tl_set_pair(SIG_RED, SIG_RED);
}

void fsm_tuning_task(void) {
    if (g_sys.mode != MODE_TUNING) {
        return;
    }

    const TuneSpec_t *spec = &kTuneTable[g_sys.tune_target];
    update_tuning_blink(spec->color);

    if (btn_consume_press(BTN_INC)) {
        adjust_edit_value(+1, spec->min_ms, spec->max_ms);
    }

    if (btn_consume_press(BTN_DEC)) {
        adjust_edit_value(-1, spec->min_ms, spec->max_ms);
    }

    if (btn_consume_press(BTN_NEXT)) {
        *get_config_field(g_sys.tune_target) = g_sys.edit_ms;
        g_sys.tune_target = spec->next_target;
        g_sys.edit_ms     = *get_config_field(g_sys.tune_target);
    }

    if (btn_consume_press(BTN_MODE)) {
        commit_and_validate_timings();
        fsm_auto_enter();
    }
}
