/*
 * Global.h
 *
 *  Created on: Oct 20, 2026
 *      Author: Admin
 */

#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include "main.h"
#include <stdint.h>

#define TIMER_CYCLE      10

/* ID software timer */
#define TMR_SECOND       0   /* 1s tick cua che do chay thuong      */
#define TMR_BLINK        1   /* 250ms -> nhay 2 Hz                   */
#define TMR_SCAN         2   /* quet 7-seg                           */
#define TMR_AUTOINC      3   /* tu tang 500ms khi giu BTN2 > 1s      */
#define NO_OF_TIMERS     4

enum Mode { MODE_NORMAL = 1, MODE_RED, MODE_AMBER, MODE_GREEN };

extern uint8_t mode;
extern uint8_t durRed, durAmber, durGreen;   /* giay, 1..99 */
extern uint8_t tmpValue;                     /* gia tri dang chinh */

#endif /* INC_GLOBAL_H_ */
