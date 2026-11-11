#ifdef SCH_HOST_TEST

#include "scheduler.h"
#include <stdio.h>
#include <string.h>
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint32_t log_t[8][64]; static int log_n[8]; static int cnt[8]; static int order_log[512]; static int order_n;
static void rec(int k) { cnt[k]++; if (log_n[k] < 64) log_t[k][log_n[k]++] = get_time(); if (order_n < 512) order_log[order_n++] = k; }
static void t0(void){rec(0);} static void t1(void){rec(1);} static void t2(void){rec(2);}
static void t3(void){rec(3);} static void t4(void){rec(4);} static void t5(void){rec(5);}

static uint32_t t9_fast_id = NO_TASK_ID;
static int t9_fast_cnt = 0;
static void t9_fast(void) { t9_fast_cnt++; }
static void t9_stop(void) { SCH_Delete_Task(t9_fast_id); }
static void t9_start(void) {
    t9_fast_id = SCH_Add_Task(t9_fast, 1, 1);
    SCH_Add_Task(t9_stop, 100, 0);
}

static void reset(void){ memset(log_n,0,sizeof log_n); memset(cnt,0,sizeof cnt); order_n=0; SCH_Init(); }
static void run(int ticks){ for(int i=0;i<ticks;i++){ SCH_Update(); SCH_Dispatch_Tasks(); } }

int main(void) {
    /* 1. five periodic tasks 0.5/1/1.5/2/2.5 s, first run after one period: exact timestamps */
    reset();
    void (*f[5])(void) = {t0,t1,t2,t3,t4};
    for (int i = 0; i < 5; i++) CHECK(SCH_Add_Task(f[i], MS_TO_TICKS(500*(i+1)), MS_TO_TICKS(500*(i+1))) != NO_TASK_ID, "add %d", i);
    run(MS_TO_TICKS(30000));
    for (int i = 0; i < 5; i++) {
        int per = 500*(i+1); int expect = 30000/per; int n = log_n[i] < 64 ? log_n[i] : 64;
        CHECK(log_n[i] == (expect < 64 ? expect : 64), "task %d ran %d times (expected %d)", i, log_n[i], expect);
        for (int k = 0; k < n; k++) CHECK(log_t[i][k] == (uint32_t)per*(k+1), "task %d run %d at %lu ms (expected %d)", i, k, (unsigned long)log_t[i][k], per*(k+1));
    }
    /* 2. same due time: FIFO order by insertion */
    reset();
    SCH_Add_Task(t0, 10, 10); SCH_Add_Task(t1, 10, 10); SCH_Add_Task(t2, 10, 10);
    run(35);
    CHECK(order_n >= 6, "ties ran %d", order_n);
    for (int k = 0; k + 2 < order_n; k += 3) CHECK(order_log[k]==0 && order_log[k+1]==1 && order_log[k+2]==2, "tie order broken at %d", k);
    /* 3. one-shot with delay: runs once, node is recycled */
    reset();
    SCH_Add_Task(t5, 30, 0); run(100);
    CHECK(log_n[5] == 1 && log_t[5][0] == 300, "one-shot ran %d times at %lu ms", log_n[5], (unsigned long)log_t[5][0]);
    for (int i = 0; i < SCH_MAX_TASKS; i++) CHECK(SCH_Add_Task(t0, 1000, 1000) != NO_TASK_ID, "recycled node %d", i);
    /* 4. table full -> error code */
    CHECK(SCH_Add_Task(t0, 1, 1) == NO_TASK_ID && Error_code_G == ERROR_SCH_TOO_MANY_TASKS, "full list not reported");
    /* 5. delete by ID keeps the other tasks on time */
    reset();
    uint32_t a = SCH_Add_Task(t0, 5, 5), b = SCH_Add_Task(t1, 12, 12), c = SCH_Add_Task(t2, 20, 20);
    run(30);   /* 300 ms */
    CHECK(SCH_Delete_Task(b) == RETURN_NORMAL, "delete b");
    int b_before = log_n[1]; run(100);
    CHECK(log_n[1] == b_before, "deleted task still runs");
    for (int k = 0; k < log_n[2]; k++) CHECK(log_t[2][k] == 200u*(k+1), "task c at %lu", (unsigned long)log_t[2][k]);
    for (int k = 0; k < log_n[0]; k++) CHECK(log_t[0][k] == 50u*(k+1), "task a at %lu", (unsigned long)log_t[0][k]);
    CHECK(SCH_Delete_Task(b) == RETURN_ERROR && Error_code_G == ERROR_SCH_CANNOT_DELETE_TASK, "double delete");
    CHECK(SCH_Delete_Task(NO_TASK_ID) == RETURN_ERROR, "delete NO_TASK_ID");
    (void)a; (void)c;
    /* 6. delayed dispatch (long task): no tick lost, schedule stays on the same time grid */
    reset();
    SCH_Add_Task(t0, 10, 10); SCH_Add_Task(t1, 25, 25);
    for (int i = 0; i < 1000; i++) { SCH_Update(); if (i % 7 == 6) { SCH_Update(); SCH_Update(); i += 2; } SCH_Dispatch_Tasks(); }
    CHECK(cnt[0] >= 60 && cnt[1] >= 20, "after long dispatch gaps t0=%d t1=%d", cnt[0], cnt[1]);
    uint32_t total = get_time() / 10;
    CHECK(cnt[0] == (int)(total / 10) || cnt[0] == (int)(total / 10) - 1, "t0 count %d vs ticks %lu (a tick was lost)", cnt[0], (unsigned long)total);
    CHECK(cnt[1] == (int)(total / 25) || cnt[1] == (int)(total / 25) - 1, "t1 count %d vs ticks %lu (a tick was lost)", cnt[1], (unsigned long)total);
    /* 7. add while overdue keeps the due time */
    reset();
    SCH_Add_Task(t0, 5, 0);
    for (int i = 0; i < 9; i++) SCH_Update();          /* head due since tick 5, 4 ticks overdue */
    SCH_Add_Task(t1, 3, 0);                            /* due at absolute tick 12 */
    SCH_Dispatch_Tasks();
    CHECK(log_n[0] == 1 && log_n[1] == 0, "late dispatch");
    for (int i = 0; i < 2; i++) { SCH_Update(); SCH_Dispatch_Tasks(); }
    CHECK(log_n[1] == 0, "t1 ran too early (tick 11)");
    SCH_Update(); SCH_Dispatch_Tasks();
    CHECK(log_n[1] == 1 && log_t[1][0] == 120, "t1 ran at %lu ms (expected 120)", (unsigned long)log_t[1][0]);

    /* 8. tasks due at the same tick always run in task-ID order, even after many re-insertions */
    reset();
    SCH_Add_Task(t0, 10, 10);
    SCH_Add_Task(t1, 20, 20);
    SCH_Add_Task(t2, 30, 30);
    for (int i = 0; i < 300; i++) {
        int before = order_n;
        SCH_Update();
        SCH_Dispatch_Tasks();
        if ((i + 1) % 60 == 0) {
            CHECK(order_n == before + 3, "expected 3 tasks at tick %d", i + 1);
            CHECK(order_log[before] == 0 && order_log[before + 1] == 1 && order_log[before + 2] == 2,
                  "re-insertion tie order broken at tick %d", i + 1);
        }
    }

    /* 9. SCH_Add_Task and SCH_Delete_Task called from inside running tasks: 100 times */
    reset();
    t9_fast_cnt = 0;
    t9_fast_id = NO_TASK_ID;
    SCH_Add_Task(t9_start, 500, 0);
    run(650);
    CHECK(t9_fast_cnt == 100, "10 ms task ran %d times (expected 100)", t9_fast_cnt);

    printf(fails ? "RESULT: %d FAILURES\n" : "RESULT: all scheduler host tests passed\n", fails);
    return fails != 0;
}

#endif /* SCH_HOST_TEST */
