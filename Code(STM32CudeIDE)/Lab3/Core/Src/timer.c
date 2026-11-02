#include <global.h>
#include <timer.h>
#include "main.h"
#include "input_reading.h"

static volatile int counter[NO_OF_TIMERS];
static volatile unsigned char flag[NO_OF_TIMERS];

void setTimer(int index, int ms) {
    if (index < 0 || index >= NO_OF_TIMERS) return;
    counter[index] = ms / TIMER_CYCLE;
    if (counter[index] <= 0) counter[index] = 1;
    flag[index] = 0;
}

unsigned char isTimerExpired(int index) {
    if (index < 0 || index >= NO_OF_TIMERS) return 0;
    if (flag[index]) { flag[index] = 0; return 1; }
    return 0;
}

void timerRun(void) {
    for (int i = 0; i < NO_OF_TIMERS; i++) {
        if (counter[i] > 0) {
            counter[i]--;
            if (counter[i] == 0) flag[i] = 1;
        }
    }
}

/* ISR chi lam viec nhe: doc nut + dem software timer */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        button_reading();
        timerRun();
    }
}
