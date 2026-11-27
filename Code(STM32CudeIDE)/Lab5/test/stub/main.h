/* Host-test stub for the STM32 HAL surface used by uart_communication.c.
 * Do NOT use this file in the firmware build: the real Core/Inc/main.h is
 * picked up by STM32CubeIDE.  The host test adds "-Itest/stub" first. */
#ifndef TEST_STUB_MAIN_H
#define TEST_STUB_MAIN_H

#include <stdint.h>

typedef enum { HAL_OK = 0, HAL_ERROR = 1, HAL_BUSY = 2, HAL_TIMEOUT = 3 } HAL_StatusTypeDef;

typedef struct { uint32_t Instance; } USART_TypeDef;
typedef struct { uint32_t Instance; } ADC_TypeDef;

typedef struct { USART_TypeDef *Instance; } UART_HandleTypeDef;
typedef struct { ADC_TypeDef   *Instance; } ADC_HandleTypeDef;

extern UART_HandleTypeDef huart2;
extern ADC_HandleTypeDef  hadc1;

uint32_t         HAL_GetTick(void);
uint32_t         HAL_ADC_GetValue(ADC_HandleTypeDef *hadc);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart,
                                    uint8_t *pData,
                                    uint16_t Size,
                                    uint32_t Timeout);

#endif /* TEST_STUB_MAIN_H */
