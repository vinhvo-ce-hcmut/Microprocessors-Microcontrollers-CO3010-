/*
 * input_reading.c
 *
 *  Created on: Oct 20, 2026
 *      Author: Admin
 */
#include "main.h"
#include "global.h"
#include "input_reading.h"

#define NO_OF_BUTTONS                3
#define DURATION_FOR_AUTO_INCREASING (1000 / TIMER_CYCLE)    /* 1s */
#define BUTTON_IS_PRESSED            GPIO_PIN_RESET          /* active-low */
#define BUTTON_IS_RELEASED           GPIO_PIN_SET

static volatile GPIO_PinState buttonBuffer[NO_OF_BUTTONS]
        = { BUTTON_IS_RELEASED, BUTTON_IS_RELEASED, BUTTON_IS_RELEASED };
static volatile GPIO_PinState debounceButtonBuffer1[NO_OF_BUTTONS]
        = { BUTTON_IS_RELEASED, BUTTON_IS_RELEASED, BUTTON_IS_RELEASED };
static volatile GPIO_PinState debounceButtonBuffer2[NO_OF_BUTTONS]
        = { BUTTON_IS_RELEASED, BUTTON_IS_RELEASED, BUTTON_IS_RELEASED };
static volatile uint8_t  flagForButtonPress1s[NO_OF_BUTTONS];
static volatile uint16_t counterForButtonPress1s[NO_OF_BUTTONS];

static GPIO_PinState readRaw(uint8_t i) {
    switch (i) {
        case 0:  return HAL_GPIO_ReadPin(BUTTON1_GPIO_Port, BUTTON1_Pin);
        case 1:  return HAL_GPIO_ReadPin(BUTTON2_GPIO_Port, BUTTON2_Pin);
        default: return HAL_GPIO_ReadPin(BUTTON3_GPIO_Port, BUTTON3_Pin);
    }
}

void button_reading(void) {
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++) {
        debounceButtonBuffer2[i] = debounceButtonBuffer1[i];
        debounceButtonBuffer1[i] = readRaw(i);
        if (debounceButtonBuffer1[i] == debounceButtonBuffer2[i])
            buttonBuffer[i] = debounceButtonBuffer1[i];

        if (buttonBuffer[i] == BUTTON_IS_PRESSED) {
            if (counterForButtonPress1s[i] < DURATION_FOR_AUTO_INCREASING) {
                counterForButtonPress1s[i]++;
            } else {
                flagForButtonPress1s[i] = 1;
            }
        } else {
            counterForButtonPress1s[i] = 0;
            flagForButtonPress1s[i] = 0;
        }
    }
}

unsigned char is_button_pressed(unsigned char index) {
    if (index >= NO_OF_BUTTONS) return 0;
    return (buttonBuffer[index] == BUTTON_IS_PRESSED);
}

unsigned char is_button_pressed_1s(unsigned char index) {
    if (index >= NO_OF_BUTTONS) return 0;
    return (flagForButtonPress1s[index] == 1);
}
