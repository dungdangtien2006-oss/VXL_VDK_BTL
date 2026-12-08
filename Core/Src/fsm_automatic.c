#include "fsm_automatic.h"
#include "fsm_manual.h"

typedef enum {
    DUR_SRC_GREEN = 0,
    DUR_SRC_AMBER = 1
} PhaseDurSrc_t;

typedef struct {
    SignalColor_t lane1;
    SignalColor_t lane2;
    AutoPhase_t   next_phase;
    PhaseDurSrc_t dur_src;
} AutoPhaseSpec_t;

static const AutoPhaseSpec_t kAutoTable[AUTO_PHASE_COUNT] = {
    [AUTO_PHASE_R1_G2] = { SIG_RED,   SIG_GREEN, AUTO_PHASE_R1_Y2, DUR_SRC_GREEN },
    [AUTO_PHASE_R1_Y2] = { SIG_RED,   SIG_AMBER, AUTO_PHASE_G1_R2, DUR_SRC_AMBER },
    [AUTO_PHASE_G1_R2] = { SIG_GREEN, SIG_RED,   AUTO_PHASE_Y1_R2, DUR_SRC_GREEN },
    [AUTO_PHASE_Y1_R2] = { SIG_AMBER, SIG_RED,   AUTO_PHASE_R1_G2, DUR_SRC_AMBER }
};

static uint32_t resolve_phase_duration(PhaseDurSrc_t src) {
    return (src == DUR_SRC_GREEN) ? g_sys.cfg.green_ms : g_sys.cfg.amber_ms;
}

static void apply_auto_phase(AutoPhase_t phase) {
    const AutoPhaseSpec_t *spec = &kAutoTable[phase];
    g_sys.auto_phase = phase;
    tl_set_pair(spec->lane1, spec->lane2);
    sw_timer_start(SW_TIMER_TRAFFIC, resolve_phase_duration(spec->dur_src));
}

void fsm_auto_enter(void) {
    g_sys.mode = MODE_AUTO;
    sw_timer_stop(SW_TIMER_BLINK);
    apply_auto_phase(AUTO_PHASE_R1_G2);
}

void fsm_auto_task(void) {
    if (g_sys.mode == MODE_BOOT) {
        tl_all_off();
        fsm_auto_enter();
        return;
    }

    if (g_sys.mode != MODE_AUTO) {
        return;
    }

    if (btn_consume_press(BTN_MODE)) {
        fsm_manual_enter();
        return;
    }

    if (sw_timer_is_expired(SW_TIMER_TRAFFIC)) {
        apply_auto_phase(kAutoTable[g_sys.auto_phase].next_phase);
    }
}
