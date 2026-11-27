/* Host-side protocol tests for Lab 5 (stop-and-wait ARQ).
 *
 * Build & run from the project root:
 *   gcc -Wall -Wextra -Itest/stub -ICore/Inc -o test/run_tests \
 *       test/test_lab5.c Core/Src/global.c Core/Src/command_parser.c \
 *       Core/Src/uart_communication.c
 *   ./test/run_tests
 */
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "command_parser.h"
#include "uart_communication.h"
#include "main.h"

/* ---- HAL stubs -----------------------------------------------------------*/
UART_HandleTypeDef huart2;
ADC_HandleTypeDef  hadc1;

#define TX_MAX 32
static uint32_t now_ms;
static uint32_t adc_reg;
static int      tx_count;
static int      adc_samples;
static char     tx_log[TX_MAX][64];

uint32_t HAL_GetTick(void) { return now_ms; }

uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *hadc) {
    (void)hadc;
    adc_samples++;
    return adc_reg;
}

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart,
                                    uint8_t *pData,
                                    uint16_t Size,
                                    uint32_t Timeout) {
    (void)huart;
    (void)Timeout;
    if (tx_count < TX_MAX) {
        uint16_t n = (Size < sizeof(tx_log[0]) - 1u) ? Size : (uint16_t)(sizeof(tx_log[0]) - 1u);
        memcpy(tx_log[tx_count], pData, n);
        tx_log[tx_count][n] = '\0';
    }
    tx_count++;
    return HAL_OK;
}

/* ---- Harness -------------------------------------------------------------*/
static int failures;

#define CHECK(cond, msg)                                                  \
    do {                                                                  \
        if (!(cond)) {                                                    \
            printf("FAIL %-34s %s (line %d)\n", __func__, (msg), __LINE__); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

/* One super-loop iteration always runs both FSMs, even with no new byte
 * (the timeout branch of the communication FSM must still be serviced). */
static void run_fsm(void) {
    int guard = 0;
    do {
        command_parser_fsm();
        uart_communication_fsm();
    } while ((index_read != index_buffer || command_flag != CMD_NONE) && guard++ < 1000);
}

static void feed(const char *s) {
    while (*s) {
        Buffer_Push((uint8_t)*s++);
    }
    run_fsm();
}

static void advance(uint32_t ms) {
    now_ms += ms;
    run_fsm();
}

/* Leave the link FSM in IDLE and clear all shared state. */
static void reset_world(void) {
    feed("!OK#");                 /* no-op in IDLE, ends WAIT_OK otherwise */
    command_flag = CMD_NONE;
    index_read = 0;
    index_buffer = 0;
    memset(buffer, 0, sizeof(buffer));
    memset(tx_log, 0, sizeof(tx_log));
    now_ms = 1000;
    adc_reg = 0;
    tx_count = 0;
    adc_samples = 0;
}

static int packet_is(int i, const char *expected) {
    return i < tx_count && strcmp(tx_log[i], expected) == 0;
}

/* ---- Tests ---------------------------------------------------------------*/
static void test_one_packet_per_rst(void) {
    reset_world();
    adc_reg = 1234;
    feed("!RST#");
    CHECK(tx_count == 1, "exactly one packet sent");
    CHECK(packet_is(0, "!ADC=1234#\r\n"), "packet payload and CRLF");
    CHECK(adc_samples == 1, "ADC sampled once");
}

static void test_no_retx_before_timeout(void) {
    reset_world();
    adc_reg = 1234;
    feed("!RST#");
    advance(2999);
    CHECK(tx_count == 1, "no retransmission before 3 s");
}

static void test_retx_after_timeout_keeps_value(void) {
    reset_world();
    adc_reg = 1234;
    feed("!RST#");
    advance(2999);
    adc_reg = 4095;               /* user turns the potentiometer */
    advance(1);
    CHECK(tx_count == 2, "retransmission at 3 s");
    CHECK(packet_is(1, "!ADC=1234#\r\n"), "retransmission keeps old value");
    CHECK(adc_samples == 1, "no re-sampling on retransmission");
}

static void test_retx_repeats_every_3s(void) {
    reset_world();
    adc_reg = 321;
    feed("!RST#");
    advance(3000);
    advance(3000);
    advance(3000);
    CHECK(tx_count == 4, "one retransmission per 3 s");
    CHECK(packet_is(3, "!ADC=321#\r\n"), "all retransmissions use old value");
    CHECK(adc_samples == 1, "ADC still sampled only once");
}

static void test_ok_stops_sending(void) {
    reset_world();
    adc_reg = 2000;
    feed("!RST#");
    advance(3000);
    feed("!OK#");
    advance(10000);
    CHECK(tx_count == 2, "no packet after !OK#");
}

static void test_new_rst_after_ok_resamples(void) {
    reset_world();
    adc_reg = 111;
    feed("!RST#");
    feed("!OK#");
    adc_reg = 2222;
    feed("!RST#");
    CHECK(tx_count == 2, "second request gets its own packet");
    CHECK(packet_is(0, "!ADC=111#\r\n"), "first packet");
    CHECK(packet_is(1, "!ADC=2222#\r\n"), "new value after !OK#");
    CHECK(adc_samples == 2, "ADC sampled again for the new request");
}

static void test_garbage_and_unknown_ignored(void) {
    reset_world();
    feed("abc");
    feed("!XYZ#");
    feed("!OK");
    CHECK(tx_count == 0, "no response to garbage or unknown command");
}

static void test_restart_marker_resync(void) {
    reset_world();
    adc_reg = 77;
    feed("!RS!RST#");             /* '!' inside a frame restarts it */
    CHECK(tx_count == 1, "frame resynchronised on second '!'");
    CHECK(packet_is(0, "!ADC=77#\r\n"), "payload after resync");
}

static void test_two_commands_back_to_back(void) {
    reset_world();
    adc_reg = 777;
    feed("!RST#!OK#");            /* second command must not overwrite the first */
    CHECK(tx_count == 1, "one packet for the pair");
    CHECK(packet_is(0, "!ADC=777#\r\n"), "first command wins");
    advance(10000);
    CHECK(tx_count == 1, "!OK# was still processed, so no retransmission");
}

static void test_ok_when_idle_ignored(void) {
    reset_world();
    feed("!OK#");
    advance(10000);
    CHECK(tx_count == 0, "!OK# in IDLE is ignored");
}

static void test_rst_while_waiting_ignored(void) {
    reset_world();
    adc_reg = 1234;
    feed("!RST#");
    adc_reg = 999;
    feed("!RST#");                /* ignored while waiting for !OK# */
    CHECK(tx_count == 1, "duplicate !RST# ignored");
    CHECK(adc_samples == 1, "no extra ADC sample");
    advance(3000);
    CHECK(tx_count == 2, "timeout still retransmits old packet");
    CHECK(packet_is(1, "!ADC=1234#\r\n"), "old value preserved");
}

static void test_overlong_frame_discarded(void) {
    char buf[48];
    int i = 0;
    reset_world();
    buf[i++] = '!';
    for (int k = 0; k < 40; k++) {
        buf[i++] = 'A';
    }
    buf[i++] = '#';
    buf[i] = '\0';
    feed(buf);
    CHECK(tx_count == 0, "overlong frame discarded");
    feed("!RST#");
    CHECK(tx_count == 1, "parser usable again after overlong frame");
}

static void test_ring_buffer_wrap(void) {
    reset_world();
    adc_reg = 4095;
    for (int k = 0; k < 28; k++) {
        Buffer_Push((uint8_t)'x');    /* junk just before the ring wraps */
    }
    run_fsm();                        /* parser consumes and returns to IDLE */
    CHECK(index_buffer == 28, "write index at end of the ring");
    const char *cmd = "!RST#";        /* 5 more bytes cross the end of the array */
    for (const char *p = cmd; *p; p++) {
        Buffer_Push((uint8_t)*p);
    }
    CHECK(index_buffer == 3, "write index wrapped around");
    run_fsm();
    CHECK(tx_count == 1, "command survives ring-buffer wrap");
    CHECK(packet_is(0, "!ADC=4095#\r\n"), "payload correct after wrap");
}

static void test_adc_lower_bound(void) {
    reset_world();
    adc_reg = 0;
    feed("!RST#");
    CHECK(packet_is(0, "!ADC=0#\r\n"), "ADC value 0 encoded correctly");
}

static void test_adc_upper_bound(void) {
    reset_world();
    adc_reg = 4095;
    feed("!RST#");
    CHECK(packet_is(0, "!ADC=4095#\r\n"), "ADC value 4095 encoded correctly");
}

static void test_tick_overflow(void) {
    reset_world();
    now_ms = 0xFFFFFF00u;             /* 3 s later the 32-bit tick wraps */
    adc_reg = 100;
    feed("!RST#");
    advance(2999);
    CHECK(tx_count == 1, "no early retransmission across wrap");
    advance(1);
    CHECK(tx_count == 2, "timeout detected across wrap");
    CHECK(packet_is(1, "!ADC=100#\r\n"), "value preserved across wrap");
    advance(3000);
    CHECK(tx_count == 3, "retransmissions continue after wrap");
}

static void test_late_ok_after_retx(void) {
    reset_world();
    adc_reg = 55;
    feed("!RST#");
    advance(3000);
    advance(3000);
    CHECK(tx_count == 3, "two retransmissions happened");
    feed("!OK#");
    advance(20000);
    CHECK(tx_count == 3, "late !OK# ends the session");
}

int main(void) {
    test_one_packet_per_rst();
    test_no_retx_before_timeout();
    test_retx_after_timeout_keeps_value();
    test_retx_repeats_every_3s();
    test_ok_stops_sending();
    test_new_rst_after_ok_resamples();
    test_garbage_and_unknown_ignored();
    test_restart_marker_resync();
    test_two_commands_back_to_back();
    test_ok_when_idle_ignored();
    test_rst_while_waiting_ignored();
    test_overlong_frame_discarded();
    test_ring_buffer_wrap();
    test_adc_lower_bound();
    test_adc_upper_bound();
    test_tick_overflow();
    test_late_ok_after_retx();

    if (failures == 0) {
        printf("ALL TESTS PASSED (0 failures)\n");
        return 0;
    }
    printf("%d FAILURE(S)\n", failures);
    return 1;
}
