/*
 * traffic_fsm.c
 *
 *  Created on: Oct 20, 2026
 *      Author: Admin
 */

#include "main.h"
#include "global.h"
#include "timer.h"
#include "led_display.h"
#include "traffic_fsm.h"

#define BLINK_HALF_PERIOD_MS 250

static uint8_t lastMode = 0;
static enum Light st1, st2;
static int rem1, rem2;
static uint8_t blinkOn;

static int durOf(enum Light color) {
    return (color == LIGHT_RED) ? durRed
         : (color == LIGHT_AMBER) ? durAmber : durGreen;
}

static enum Light nextOf(enum Light color) {
    return (color == LIGHT_RED) ? LIGHT_GREEN
         : (color == LIGHT_GREEN) ? LIGHT_AMBER : LIGHT_RED;
}

static void enterMode(void) {
    if (mode == MODE_NORMAL) {
        st1 = LIGHT_RED;
        rem1 = durRed;
        st2 = LIGHT_GREEN;
        rem2 = durGreen;
        setRoad(1, st1);
        setRoad(2, st2);
        setTimer(TMR_SECOND, 1000);
    } else {
        enum Light color = (mode == MODE_RED) ? LIGHT_RED
                         : (mode == MODE_AMBER) ? LIGHT_AMBER : LIGHT_GREEN;
        blinkOn = 1;
        setAllLights(color);
        setTimer(TMR_BLINK, BLINK_HALF_PERIOD_MS);
    }
}

static void runNormal(void) {
    if (isTimerExpired(TMR_SECOND)) {
        setTimer(TMR_SECOND, 1000);

        if (--rem1 <= 0) {
            st1 = nextOf(st1);
            rem1 = durOf(st1);
            setRoad(1, st1);
        }

        if (--rem2 <= 0) {
            st2 = nextOf(st2);
            rem2 = durOf(st2);
            setRoad(2, st2);
        }
    }

    updateBuffer(rem1 / 10, rem1 % 10, rem2 / 10, rem2 % 10);
}

static void runModify(void) {
    enum Light color = (mode == MODE_RED) ? LIGHT_RED
                     : (mode == MODE_AMBER) ? LIGHT_AMBER : LIGHT_GREEN;

    if (isTimerExpired(TMR_BLINK)) {
        setTimer(TMR_BLINK, BLINK_HALF_PERIOD_MS);
        blinkOn = !blinkOn;
        setAllLights(blinkOn ? color : LIGHT_OFF);
    }

    updateBuffer(0, mode, tmpValue / 10, tmpValue % 10);
}

void fsm_traffic_run(void) {
    if (mode != lastMode) {
        lastMode = mode;
        setAllLights(LIGHT_OFF);
        enterMode();
    }

    if (mode == MODE_NORMAL) {
        runNormal();
    } else {
        runModify();
    }
}
