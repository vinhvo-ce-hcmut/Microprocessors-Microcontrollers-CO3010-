#include "command_parser.h"
#include "global.h"
#include <string.h>

typedef enum { PARSER_IDLE = 0, PARSER_RECEIVING } ParserState_t;

static ParserState_t state = PARSER_IDLE;
static uint8_t cmd_data[MAX_BUFFER_SIZE];
static uint8_t cmd_len = 0;

static void parser_step(uint8_t ch) {
    switch (state) {
    case PARSER_IDLE:
        if (ch == '!') { cmd_len = 0; state = PARSER_RECEIVING; }
        break;

    case PARSER_RECEIVING:
        if (ch == '!') {                       /* new start marker: restart the frame */
            cmd_len = 0;
        } else if (ch == '#') {                /* end marker: decode the frame        */
            cmd_data[cmd_len] = '\0';
            if (strcmp((char *)cmd_data, "RST") == 0)      command_flag = CMD_RST;
            else if (strcmp((char *)cmd_data, "OK") == 0)  command_flag = CMD_OK;
            state = PARSER_IDLE;
        } else if (cmd_len < MAX_BUFFER_SIZE - 1) {
            cmd_data[cmd_len++] = ch;          /* payload character                   */
        } else {
            state = PARSER_IDLE;               /* frame too long: discard             */
        }
        break;
    }
}

/* Consume pending bytes, but stop right after one complete command so that
 * a second command in the same burst cannot overwrite command_flag. */
void command_parser_fsm(void) {
    while (index_read != index_buffer && command_flag == CMD_NONE) {
        uint8_t ch = buffer[index_read];
        index_read = (uint8_t)((index_read + 1) % MAX_BUFFER_SIZE);
        parser_step(ch);
    }
}
