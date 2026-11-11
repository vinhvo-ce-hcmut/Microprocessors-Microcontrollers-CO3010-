#ifdef LOG_HOST_TEST

#include "scheduler.h"
#include "log.h"
#include <stdio.h>
#include <string.h>

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define SINK_MAX 512
static uint32_t sink_t[SINK_MAX];
static char sink_tag[SINK_MAX][64];
static int sink_cnt = 0;

void log_sink(uint32_t t, const char *tag) {
    if (sink_cnt < SINK_MAX) {
        sink_t[sink_cnt] = t;
        strncpy(sink_tag[sink_cnt], tag, 63);
        sink_tag[sink_cnt][63] = '\0';
        sink_cnt++;
    }
}

int main(void) {
    SCH_Init();
    sink_cnt = 0;

    /* 1. Log_Time with SCH time */
    Log_Time("msg1");
    SCH_Update(); /* +10 ms */
    Log_Time("msg2");
    Log_Flush();

    CHECK(sink_cnt == 2, "expected 2 flushed messages, got %d", sink_cnt);
    CHECK(sink_t[0] == 0, "msg1 time was %lu", (unsigned long)sink_t[0]);
    CHECK(sink_t[1] == 10, "msg2 time was %lu", (unsigned long)sink_t[1]);
    CHECK(strcmp(sink_tag[0], "msg1") == 0, "tag 0 was %s", sink_tag[0]);
    CHECK(strcmp(sink_tag[1], "msg2") == 0, "tag 1 was %s", sink_tag[1]);

    /* 2. Flush drains queue (subsequent flush outputs nothing) */
    sink_cnt = 0;
    Log_Flush();
    CHECK(sink_cnt == 0, "flush on empty queue produced messages");

    /* 3. Overflow drops entries and increments Log_Dropped */
    for (int i = 0; i < LOG_LINES + 5; i++) {
        Log_Time("overflow");
    }
    CHECK(Log_Dropped() > 0, "dropped counter did not increase on overflow");
    sink_cnt = 0;
    Log_Flush();
    CHECK(sink_cnt == LOG_LINES - 1, "expected queue capacity %d, flushed %d", LOG_LINES - 1, sink_cnt);

    printf(fails ? "RESULT: %d FAILURES\n" : "RESULT: log + scheduler host tests passed\n", fails);
    return fails != 0;
}

#endif

