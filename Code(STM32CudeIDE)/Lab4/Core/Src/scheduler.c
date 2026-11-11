#include "scheduler.h"

#ifdef SCH_HOST_TEST
  #define SCH_ENTER()   do {} while (0)
  #define SCH_EXIT()    do {} while (0)
  #define SCH_SLEEP()   do {} while (0)
#else
  #include "main.h"
  #define SCH_ENTER()   uint32_t sch_primask = __get_PRIMASK(); __disable_irq()
  #define SCH_EXIT()    __set_PRIMASK(sch_primask)
  #define SCH_SLEEP()   __WFI()
#endif

typedef struct {
    void   (*pTask)(void);
    uint32_t Delay;
    uint32_t Period;      /* 0 = one-shot */
    uint32_t TaskID;
    int8_t   next;        /* index of next node, -1 = end (also used by the free list) */
} sTask;

static sTask tasks[SCH_MAX_TASKS];
static int8_t head = -1;
static int8_t freeList = -1;
static volatile uint32_t sysTick = 0;
static volatile uint32_t overdue = 0;   /* ticks that arrived while the head was already due */
static uint32_t nextID = 1;
uint8_t Error_code_G = 0;

static void insertNode(int8_t n, uint32_t delay) {
    int8_t prev = -1, cur = head;
    while (cur != -1 && (tasks[cur].Delay < delay ||
                        (tasks[cur].Delay == delay && tasks[cur].TaskID < tasks[n].TaskID))) {
        delay -= tasks[cur].Delay;
        prev = cur;
        cur = tasks[cur].next;
    }
    tasks[n].Delay = delay;
    tasks[n].next = cur;
    if (cur != -1) tasks[cur].Delay -= delay;
    if (prev == -1) head = n; else tasks[prev].next = n;
}

void SCH_Init(void) {
    SCH_ENTER();
    for (int8_t i = 0; i < SCH_MAX_TASKS; i++) {
        tasks[i].pTask = 0; tasks[i].Delay = 0; tasks[i].Period = 0; tasks[i].TaskID = NO_TASK_ID;
        tasks[i].next = (i + 1 < SCH_MAX_TASKS) ? (int8_t)(i + 1) : (int8_t)-1;
    }
    freeList = 0; head = -1; sysTick = 0; overdue = 0; nextID = 1; Error_code_G = 0;
    SCH_EXIT();
}

/* ISR: O(1) */
void SCH_Update(void) {
    sysTick++;
    if (head != -1) {
        if (tasks[head].Delay > 0) tasks[head].Delay--;
        else overdue++;
    }
}

uint32_t SCH_Add_Task(void (*pFunction)(void), uint32_t DELAY, uint32_t PERIOD) {
    SCH_ENTER();
    if (pFunction == 0 || freeList == -1) {
        Error_code_G = ERROR_SCH_TOO_MANY_TASKS;
        SCH_EXIT();
        return NO_TASK_ID;
    }
    int8_t n = freeList;
    freeList = tasks[n].next;
    tasks[n].pTask = pFunction;
    tasks[n].Period = PERIOD;
    tasks[n].TaskID = nextID++;
    if (nextID == NO_TASK_ID) nextID++;
    uint32_t id = tasks[n].TaskID;
    insertNode(n, DELAY + overdue);       /* the list lags real time by `overdue` ticks */
    SCH_EXIT();
    return id;
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    SCH_ENTER();
    int8_t prev = -1, cur = head;
    while (cur != -1 && tasks[cur].TaskID != taskID) { prev = cur; cur = tasks[cur].next; }
    if (taskID == NO_TASK_ID || cur == -1) {
        Error_code_G = ERROR_SCH_CANNOT_DELETE_TASK;
        SCH_EXIT();
        return RETURN_ERROR;
    }
    int8_t succ = tasks[cur].next;
    if (succ != -1) tasks[succ].Delay += tasks[cur].Delay;   /* keep later tasks on time */
    if (prev == -1) head = succ; else tasks[prev].next = succ;
    tasks[cur].pTask = 0; tasks[cur].TaskID = NO_TASK_ID;
    tasks[cur].next = freeList; freeList = cur;
    SCH_EXIT();
    return RETURN_NORMAL;
}

void SCH_Dispatch_Tasks(void) {
    for (;;) {
        void (*fn)(void);
        SCH_ENTER();
        if (head != -1 && tasks[head].Delay > 0 && overdue > 0) {   /* catch up on ticks that were not applied */
            uint32_t take = (overdue < tasks[head].Delay) ? overdue : tasks[head].Delay;
            tasks[head].Delay -= take;
            overdue -= take;
        }
        if (head == -1 || tasks[head].Delay != 0) { SCH_EXIT(); break; }
        int8_t n = head;
        head = tasks[n].next;
        fn = tasks[n].pTask;
        if (tasks[n].Period) {
            insertNode(n, tasks[n].Period);   /* relative to its own due time: no drift */
        } else {
            tasks[n].pTask = 0; tasks[n].TaskID = NO_TASK_ID;
            tasks[n].next = freeList; freeList = n;
        }
        SCH_EXIT();
        fn();                                 /* run outside the critical section */
    }
    SCH_SLEEP();
}

uint32_t get_time(void) {
    return sysTick * TICK_MS;
}
