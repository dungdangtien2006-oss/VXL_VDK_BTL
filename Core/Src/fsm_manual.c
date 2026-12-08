#include "fsm_manual.h"
#include "fsm_tuning.h"

static void apply_manual_lights(ManualPhase_t phase) {
    if (phase == MAN_PHASE_R1_G2) {
        tl_set_pair(SIG_RED, SIG_GREEN);
    } else {
        tl_set_pair(SIG_GREEN, SIG_RED);
    }
}

void fsm_manual_enter(void) {
    g_sys.mode         = MODE_MANUAL;
    g_sys.manual_phase = MAN_PHASE_R1_G2;
    sw_timer_stop(SW_TIMER_TRAFFIC);
    sw_timer_stop(SW_TIMER_BLINK);
    apply_manual_lights(g_sys.manual_phase);
}

void fsm_manual_task(void) {
    if (g_sys.mode != MODE_MANUAL) {
        return;
    }

    if (btn_consume_press(BTN_MODE)) {
        fsm_tuning_enter();
        return;
    }

    if (btn_consume_press(BTN_NEXT)) {
        g_sys.manual_phase = (g_sys.manual_phase == MAN_PHASE_R1_G2)
                           ? MAN_PHASE_G1_R2
                           : MAN_PHASE_R1_G2;
        apply_manual_lights(g_sys.manual_phase);
    }
}
