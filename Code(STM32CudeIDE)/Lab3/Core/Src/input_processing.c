/*
 * input_processing.c
 *
 *  Created on: Oct 20, 2026
 *      Author: Admin
 */

#include "main.h"
#include "global.h"
#include "timer.h"
#include "input_reading.h"
#include "input_processing.h"

#define AUTO_INC_PERIOD_MS 500

uint8_t mode     = MODE_NORMAL;
uint8_t durRed   = 5;
uint8_t durAmber = 2;
uint8_t durGreen = 3;
uint8_t tmpValue = 0;

enum ButtonState { BUTTON_RELEASED, BUTTON_PRESSED, BUTTON_PRESSED_MORE_THAN_1_SECOND };
static enum ButtonState buttonState[3] = { BUTTON_RELEASED, BUTTON_RELEASED, BUTTON_RELEASED };

static uint8_t button_event(uint8_t i, uint8_t repeat) {
    switch (buttonState[i]) {
        case BUTTON_RELEASED:
            if (is_button_pressed(i)) {
                buttonState[i] = BUTTON_PRESSED;
                return 1;
            }
            break;
        case BUTTON_PRESSED:
            if (!is_button_pressed(i)) {
                buttonState[i] = BUTTON_RELEASED;
            } else if (is_button_pressed_1s(i)) {
                buttonState[i] = BUTTON_PRESSED_MORE_THAN_1_SECOND;
                if (repeat) {
                    setTimer(TMR_AUTOINC, AUTO_INC_PERIOD_MS);
                }
            }
            break;
        case BUTTON_PRESSED_MORE_THAN_1_SECOND:
            if (!is_button_pressed(i)) {
                buttonState[i] = BUTTON_RELEASED;
            } else if (repeat && isTimerExpired(TMR_AUTOINC)) {
                setTimer(TMR_AUTOINC, AUTO_INC_PERIOD_MS);
                return 1;
            }
            break;
    }
    return 0;
}

static uint8_t currentDuration(void) {
    switch (mode) {
        case MODE_RED:   return durRed;
        case MODE_AMBER: return durAmber;
        case MODE_GREEN: return durGreen;
        default:         return 0;
    }
}

/* BTN3: ghi gia tri dang chinh vao thoi gian tuong ung. */
static void applyValue(void) {
    switch (mode) {
        case MODE_RED:   durRed = tmpValue;   break;
        case MODE_AMBER: durAmber = tmpValue; break;
        case MODE_GREEN: durGreen = tmpValue; break;

        default:
            return;
    }
    tmpValue = currentDuration();
}

void fsm_for_input_processing(void) {
    uint8_t evMode = button_event(0, 0);
    uint8_t evInc  = button_event(1, 1);
    uint8_t evSet  = button_event(2, 0);

    if (evMode) {
        mode = (mode % 4) + 1;                  /* 1->2->3->4->1 */
        tmpValue = currentDuration();           /* nap gia tri hien tai khi vao mode chinh */
        return;
    }
    if (mode == MODE_NORMAL) return;

    if (evInc) {
        tmpValue++;
        if (tmpValue > 99) tmpValue = 1;
    }
    if (evSet) {
        applyValue();
    }
}
