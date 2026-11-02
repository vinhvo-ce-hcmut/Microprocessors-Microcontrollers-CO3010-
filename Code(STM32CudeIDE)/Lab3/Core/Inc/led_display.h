/*
 * led_display.h
 *
 *  Created on: Oct 20, 2026
 *      Author: Admin
 */

#ifndef INC_LED_DISPLAY_H_
#define INC_LED_DISPLAY_H_

#include <stdint.h>

#define LED_ON    GPIO_PIN_RESET
#define LED_OFF   GPIO_PIN_SET
#define EN_ON     GPIO_PIN_RESET
#define EN_OFF    GPIO_PIN_SET
#define SEG_ON    GPIO_PIN_RESET
#define SEG_OFF   GPIO_PIN_SET

#define SCAN_PERIOD_MS 250

enum Light { LIGHT_OFF, LIGHT_RED, LIGHT_AMBER, LIGHT_GREEN };

void led_display_init(void);
void led_display_run(void);
void updateBuffer(int d0, int d1, int d2, int d3);
void display7SEG(int num);
void scan7SEG(void);

void setRoad(int road, enum Light color);
void setAllLights(enum Light color);

#endif /* INC_LED_DISPLAY_H_ */
