#include "log.h"
#include "scheduler.h"
#include <string.h>

#ifdef LOG_HOST_TEST
  extern void log_sink(uint32_t t, const char *tag);
  #define LOG_OUT(t, tag)  log_sink((t), (tag))
#else
  #include "main.h"
  #include <stdio.h>
  #define LOG_OUT(t, tag)  printf("[%lu ms] %s\r\n", (unsigned long)(t), (tag))
#endif

typedef struct { uint32_t t; const char *tag; } LogEntry;

static LogEntry queue[LOG_LINES];
static volatile uint8_t wr = 0, rd = 0;
static volatile uint32_t dropped = 0;

void Log_Time(const char *tag) {
    uint8_t next = (uint8_t)((wr + 1) % LOG_LINES);
    if (next == rd) { dropped++; return; }
    queue[wr].t = get_time();          /* timestamp is taken when the task starts */
    queue[wr].tag = tag;               /* tag must be a string literal */
    wr = next;
}

void Log_Flush(void) {
    while (rd != wr) {
        LogEntry e = queue[rd];
        rd = (uint8_t)((rd + 1) % LOG_LINES);
        LOG_OUT(e.t, e.tag);
    }
}

uint32_t Log_Dropped(void) { return dropped; }
