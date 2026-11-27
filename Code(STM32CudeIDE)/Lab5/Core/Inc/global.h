#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>

#define MAX_BUFFER_SIZE   30
#define TIMEOUT_MS        3000
#define LED_PERIOD_MS     500

#define CMD_NONE          0
#define CMD_RST           1
#define CMD_OK            2

extern uint8_t           temp;                       /* 1-byte RX target of HAL_UART_Receive_IT */
extern uint8_t           buffer[MAX_BUFFER_SIZE];    /* ring buffer filled by the ISR           */
extern volatile uint8_t  index_buffer;               /* write index (ISR)                       */
extern volatile uint8_t  index_read;                 /* read index  (main loop)                 */
extern volatile uint8_t  command_flag;               /* CMD_NONE / CMD_RST / CMD_OK             */

void Buffer_Push(uint8_t ch);                        /* called from the RX-complete ISR         */

#endif /* INC_GLOBAL_H_ */
