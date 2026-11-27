#include "global.h"

uint8_t          temp = 0;
uint8_t          buffer[MAX_BUFFER_SIZE];
volatile uint8_t index_buffer = 0;
volatile uint8_t index_read   = 0;
volatile uint8_t command_flag = CMD_NONE;

void Buffer_Push(uint8_t ch) {
    buffer[index_buffer] = ch;
    index_buffer = (uint8_t)((index_buffer + 1) % MAX_BUFFER_SIZE);
}
