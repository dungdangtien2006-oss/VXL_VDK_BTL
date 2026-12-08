#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include "main.h"
#include <stdint.h>

typedef enum {
    BTN_MODE = 0,   /* D7 - PA8 */
    BTN_NEXT = 1,   /* D8 - PA9 */
    BTN_INC  = 2,   /* D9 - PC7 */
    BTN_DEC  = 3,   /* D10 - PB6 */
    BTN_TOTAL = 4
} BtnId_t;

void    btn_init(void);
void    btn_scan_task(void);
uint8_t btn_consume_press(BtnId_t id);
uint8_t btn_is_held_1s(BtnId_t id);

#endif /* INC_BUTTON_H_ */
