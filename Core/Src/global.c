#include "global.h"
#include <stdio.h>

SystemContext_t g_sys;

void sys_context_init(void) {
    g_sys.mode         = MODE_BOOT;
    g_sys.auto_phase   = AUTO_PHASE_R1_G2;
    g_sys.manual_phase = MAN_PHASE_R1_G2;
    g_sys.tune_target  = TUNE_RED;
    g_sys.cfg.red_ms   = DEFAULT_RED_MS;
    g_sys.cfg.amber_ms = DEFAULT_AMBER_MS;
    g_sys.cfg.green_ms = DEFAULT_GREEN_MS;
    g_sys.edit_ms      = DEFAULT_RED_MS;
}

static void format_env_line(char *buf, size_t size) {
    int temp_i = (int)dht20_get_temperature();
    int humi_i = (int)dht20_get_humidity();
    snprintf(buf, size, "T:%2dC   H:%2d%%   ", temp_i, humi_i);
}

static void render_auto_screen(char *row0, size_t s0, char *row1, size_t s1) {
    uint32_t rem_s   = (sw_timer_remaining_ms(SW_TIMER_TRAFFIC) + 999U) / 1000U;
    uint32_t amber_s = g_sys.cfg.amber_ms / 1000U;

    char     ch1 = 'R', ch2 = 'G';
    uint32_t t1  = 0U,  t2  = 0U;

    switch (g_sys.auto_phase) {
        case AUTO_PHASE_R1_G2:
            ch1 = 'R'; t1 = rem_s + amber_s;
            ch2 = 'G'; t2 = rem_s;
            break;
        case AUTO_PHASE_R1_Y2:
            ch1 = 'R'; t1 = rem_s;
            ch2 = 'Y'; t2 = rem_s;
            break;
        case AUTO_PHASE_G1_R2:
            ch1 = 'G'; t1 = rem_s;
            ch2 = 'R'; t2 = rem_s + amber_s;
            break;
        case AUTO_PHASE_Y1_R2:
        default:
            ch1 = 'Y'; t1 = rem_s;
            ch2 = 'R'; t2 = rem_s;
            break;
    }

    snprintf(row0, s0, "AUTO 1:%c%02lu 2:%c%02lu", ch1, (unsigned long)t1, ch2, (unsigned long)t2);
    format_env_line(row1, s1);
}

static void render_manual_screen(char *row0, size_t s0, char *row1, size_t s1) {
    if (g_sys.manual_phase == MAN_PHASE_R1_G2) {
        snprintf(row0, s0, "MANUAL 1:R  2:G ");
    } else {
        snprintf(row0, s0, "MANUAL 1:G  2:R ");
    }
    format_env_line(row1, s1);
}

static void render_tuning_screen(char *row0, size_t s0, char *row1, size_t s1) {
    static const char *kTuneTitles[TUNE_TARGET_COUNT] = {
        [TUNE_RED]   = "TUNING RED      ",
        [TUNE_AMBER] = "TUNING AMBER    ",
        [TUNE_GREEN] = "TUNING GREEN    "
    };

    const char *title = (g_sys.tune_target < TUNE_TARGET_COUNT)
                      ? kTuneTitles[g_sys.tune_target]
                      : "TUNING          ";

    snprintf(row0, s0, "%s", title);
    snprintf(row1, s1, "TIME: %2lu s      ", (unsigned long)(g_sys.edit_ms / 1000U));
}

void ui_lcd_refresh_task(void) {
    char row0[24];
    char row1[24];

    switch (g_sys.mode) {
        case MODE_AUTO:
            render_auto_screen(row0, sizeof(row0), row1, sizeof(row1));
            break;
        case MODE_MANUAL:
            render_manual_screen(row0, sizeof(row0), row1, sizeof(row1));
            break;
        case MODE_TUNING:
            render_tuning_screen(row0, sizeof(row0), row1, sizeof(row1));
            break;
        case MODE_BOOT:
        default:
            snprintf(row0, sizeof(row0), "SYSTEM STARTING ");
            snprintf(row1, sizeof(row1), "                ");
            break;
    }

    lcd_goto(0U, 0U);
    lcd_puts(row0);
    lcd_goto(1U, 0U);
    lcd_puts(row1);
}
