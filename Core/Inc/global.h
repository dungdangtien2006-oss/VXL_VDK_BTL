#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"
#include "dht20.h"

#define DEFAULT_RED_MS      5000U
#define DEFAULT_AMBER_MS    2000U
#define DEFAULT_GREEN_MS    3000U

#define MIN_RED_MS          2000U
#define MIN_PHASE_MS        1000U
#define MAX_PHASE_MS        99000U
#define TUNE_STEP_MS        1000U
#define TUNE_BLINK_MS       500U

typedef enum {
    MODE_BOOT = 0,
    MODE_AUTO,
    MODE_MANUAL,
    MODE_TUNING
} SysMode_t;

typedef enum {
    AUTO_PHASE_R1_G2 = 0,
    AUTO_PHASE_R1_Y2,
    AUTO_PHASE_G1_R2,
    AUTO_PHASE_Y1_R2,
    AUTO_PHASE_COUNT
} AutoPhase_t;

typedef enum {
    MAN_PHASE_R1_G2 = 0,
    MAN_PHASE_G1_R2 = 1
} ManualPhase_t;

typedef enum {
    TUNE_RED = 0,
    TUNE_AMBER,
    TUNE_GREEN,
    TUNE_TARGET_COUNT
} TuneTarget_t;

typedef struct {
    uint32_t red_ms;
    uint32_t amber_ms;
    uint32_t green_ms;
} TimingConfig_t;

typedef struct {
    SysMode_t      mode;
    AutoPhase_t    auto_phase;
    ManualPhase_t  manual_phase;
    TuneTarget_t   tune_target;
    TimingConfig_t cfg;
    uint32_t       edit_ms;
} SystemContext_t;

extern SystemContext_t g_sys;

void sys_context_init(void);
void ui_lcd_refresh_task(void);

#endif /* INC_GLOBAL_H_ */
