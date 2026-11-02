/*
 * led_display.c
 *
 *  Created on: Oct 20, 2026
 *      Author: Admin
 */

#include "main.h"
#include "global.h"
#include "led_display.h"

static int led_buffer[4] = { 0, 0, 0, 0 };
static int frame_buffer[4] = { 0, 0, 0, 0 };   /* snapshot shown during one full scan */
static uint8_t index_led = 0;
static uint32_t last_scan_tick;

#define SEGMENT_MASK (SEG0_Pin | SEG1_Pin | SEG2_Pin | SEG3_Pin \
                    | SEG4_Pin | SEG5_Pin | SEG6_Pin)
#define DIGIT_ENABLE_MASK (EN0_Pin | EN1_Pin | EN2_Pin | EN3_Pin)

static const uint8_t SEG_CODE[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};
static void enableDigit(uint8_t idx) {
    GPIOA->BSRR = DIGIT_ENABLE_MASK;
    if (idx < 4) {
        GPIOA->BRR = (uint32_t)(EN0_Pin << idx);
    }
}

void display7SEG(int num) {
    if (num < 0 || num > 9) num = 0;
    GPIOB->BSRR = SEGMENT_MASK;
    GPIOB->BRR = SEG_CODE[num] & SEGMENT_MASK;
}

void updateBuffer(int d0, int d1, int d2, int d3) {
    led_buffer[0] = d0; led_buffer[1] = d1;
    led_buffer[2] = d2; led_buffer[3] = d3;
}

void scan7SEG(void) {
    if (index_led == 0) {
        for (uint8_t i = 0; i < 4; i++) frame_buffer[i] = led_buffer[i];
    }
    enableDigit(4);
    display7SEG(frame_buffer[index_led]);
    enableDigit(index_led);
    index_led = (index_led + 1) % 4;
}

void led_display_init(void) {
    setAllLights(LIGHT_OFF);
    enableDigit(4);
    display7SEG(0);
    last_scan_tick = HAL_GetTick();
}

void led_display_run(void) {
    uint32_t now = HAL_GetTick();
    if ((uint32_t)(now - last_scan_tick) >= SCAN_PERIOD_MS) {
        last_scan_tick = now;
        scan7SEG();
    }
}

static void writeRoad(int road, uint8_t r, uint8_t a, uint8_t g) {
    if (road == 1) {
        HAL_GPIO_WritePin(RED_1_GPIO_Port,   RED_1_Pin,   r ? LED_ON : LED_OFF);
        HAL_GPIO_WritePin(AMBER_1_GPIO_Port, AMBER_1_Pin, a ? LED_ON : LED_OFF);
        HAL_GPIO_WritePin(GREEN_1_GPIO_Port, GREEN_1_Pin, g ? LED_ON : LED_OFF);
    } else {
        HAL_GPIO_WritePin(RED_2_GPIO_Port,   RED_2_Pin,   r ? LED_ON : LED_OFF);
        HAL_GPIO_WritePin(AMBER_2_GPIO_Port, AMBER_2_Pin, a ? LED_ON : LED_OFF);
        HAL_GPIO_WritePin(GREEN_2_GPIO_Port, GREEN_2_Pin, g ? LED_ON : LED_OFF);
    }
}

void setRoad(int road, enum Light color) {
    writeRoad(road, color == LIGHT_RED, color == LIGHT_AMBER, color == LIGHT_GREEN);
}

void setAllLights(enum Light color) {
    setRoad(1, color);
    setRoad(2, color);
}
