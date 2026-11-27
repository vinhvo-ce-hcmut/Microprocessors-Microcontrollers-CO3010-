#include "uart_communication.h"
#include "global.h"
#include "main.h"
#include <stdio.h>

extern UART_HandleTypeDef huart2;
extern ADC_HandleTypeDef hadc1;

typedef enum { COMM_IDLE = 0, COMM_WAIT_OK } CommState_t;

static CommState_t state     = COMM_IDLE;
static uint32_t    adc_value = 0;      /* kept between retransmissions */
static uint32_t    t_sent    = 0;
static char        txbuf[24];

static void send_packet(void) {
    int len = snprintf(txbuf, sizeof(txbuf), "!ADC=%lu#\r\n", (unsigned long)adc_value);
    HAL_UART_Transmit(&huart2, (uint8_t *)txbuf, (uint16_t)len, 1000);
}

void uart_communication_fsm(void) {
    uint8_t cmd = command_flag;            /* consume the command */
    command_flag = CMD_NONE;

    switch (state) {
    case COMM_IDLE:
        if (cmd == CMD_RST) {
            adc_value = HAL_ADC_GetValue(&hadc1);   /* sample only on a NEW request */
            t_sent = HAL_GetTick();
            send_packet();
            state = COMM_WAIT_OK;
        }
        break;

    case COMM_WAIT_OK:
        if (cmd == CMD_OK) {
            state = COMM_IDLE;
        } else if (HAL_GetTick() - t_sent >= TIMEOUT_MS) {
            t_sent = HAL_GetTick();
            send_packet();                          /* same adc_value: no re-sampling */
        }
        break;
    }
}
