#ifdef LOG_HOST_TEST

#include "scheduler.h"
#include "tasks.h"
#include "log.h"
#include <stdio.h>
#include <string.h>

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define SINK_MAX 4096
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

    Tasks_Register();

    /* Simulate 30 seconds (3000 ticks) */
    for (int i = 0; i < 3000; i++) {
        SCH_Update();
        SCH_Dispatch_Tasks();
        Log_Flush();
    }

    CHECK(Log_Dropped() == 0, "log entries were dropped: %lu", (unsigned long)Log_Dropped());

    /* Counters for each type of message */
    int cnt_led0 = 0, cnt_led1 = 0, cnt_led2 = 0, cnt_led3 = 0, cnt_led4 = 0;
    int cnt_oneA = 0, cnt_oneB = 0, cnt_oneC = 0;
    int cnt_t10 = 0;
    uint32_t time_oneA = 0, time_oneB = 0, time_oneC = 0;
    uint32_t first_t10 = 0, last_t10 = 0;

    for (int i = 0; i < sink_cnt; i++) {
        uint32_t t = sink_t[i];
        const char *tag = sink_tag[i];

        if (strstr(tag, "LED0")) {
            cnt_led0++;
            CHECK(t % 500 == 0, "LED0 at unexpected time %lu", (unsigned long)t);
        } else if (strstr(tag, "LED1")) {
            cnt_led1++;
            CHECK(t % 1000 == 0, "LED1 at unexpected time %lu", (unsigned long)t);
        } else if (strstr(tag, "LED2")) {
            cnt_led2++;
            CHECK(t % 1500 == 0, "LED2 at unexpected time %lu", (unsigned long)t);
        } else if (strstr(tag, "LED3")) {
            cnt_led3++;
            CHECK(t % 2000 == 0, "LED3 at unexpected time %lu", (unsigned long)t);
        } else if (strstr(tag, "LED4")) {
            cnt_led4++;
            CHECK(t % 2500 == 0, "LED4 at unexpected time %lu", (unsigned long)t);
        } else if (strstr(tag, "ONESHOT A")) {
            cnt_oneA++; time_oneA = t;
        } else if (strstr(tag, "ONESHOT B")) {
            cnt_oneB++; time_oneB = t;
        } else if (strstr(tag, "ONESHOT C")) {
            cnt_oneC++; time_oneC = t;
        } else if (strcmp(tag, "T10") == 0) {
            cnt_t10++;
            if (cnt_t10 == 1) first_t10 = t;
            last_t10 = t;
        }
    }

    /* 1. Periodic tasks count */
    CHECK(cnt_led0 == 60, "LED0 count %d (expected 60)", cnt_led0);
    CHECK(cnt_led1 == 30, "LED1 count %d (expected 30)", cnt_led1);
    CHECK(cnt_led2 == 20, "LED2 count %d (expected 20)", cnt_led2);
    CHECK(cnt_led3 == 15, "LED3 count %d (expected 15)", cnt_led3);
    CHECK(cnt_led4 == 12, "LED4 count %d (expected 12)", cnt_led4);

    /* 2. One-shots */
    CHECK(cnt_oneA == 1 && time_oneA == 1200, "ONESHOT A count %d time %lu", cnt_oneA, (unsigned long)time_oneA);
    CHECK(cnt_oneB == 1 && time_oneB == 2400, "ONESHOT B count %d time %lu", cnt_oneB, (unsigned long)time_oneB);
    CHECK(cnt_oneC == 1 && time_oneC == 3300, "ONESHOT C count %d time %lu", cnt_oneC, (unsigned long)time_oneC);

    /* 3. T10 10ms window */
    CHECK(cnt_t10 == 1000, "T10 count %d (expected 1000)", cnt_t10);
    CHECK(first_t10 == 5010, "first T10 at %lu (expected 5010)", (unsigned long)first_t10);
    CHECK(last_t10 == 15000, "last T10 at %lu (expected 15000)", (unsigned long)last_t10);

    /* 4. Ties at 5000 ms: order should be LED0, LED1, LED4, FastStart */
    int idx_5000 = -1;
    for (int i = 0; i < sink_cnt; i++) {
        if (sink_t[i] == 5000) { idx_5000 = i; break; }
    }
    CHECK(idx_5000 >= 0, "no logs at 5000 ms");
    if (idx_5000 >= 0) {
        CHECK(strstr(sink_tag[idx_5000], "LED0"), "5000ms item 0: %s", sink_tag[idx_5000]);
        CHECK(strstr(sink_tag[idx_5000 + 1], "LED1"), "5000ms item 1: %s", sink_tag[idx_5000 + 1]);
        CHECK(strstr(sink_tag[idx_5000 + 2], "LED4"), "5000ms item 2: %s", sink_tag[idx_5000 + 2]);
        CHECK(strstr(sink_tag[idx_5000 + 3], "T10 started"), "5000ms item 3: %s", sink_tag[idx_5000 + 3]);
    }

    printf(fails ? "RESULT: %d FAILURES\n" : "RESULT: demo script host test passed\n", fails);
    return fails != 0;
}

#endif

