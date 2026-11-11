#include "tasks.h"
#include "log.h"
#include "scheduler.h"

#ifdef SCH_HOST_TEST
#define TOGGLE_LED(i) ((void)(i))
#else
#include "main.h"
static void toggleLed(uint8_t i) {
  switch (i) {
  case 0:
    HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin);
    break;
  case 1:
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
    break;
  case 2:
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
    break;
  case 3:
    HAL_GPIO_TogglePin(LED3_GPIO_Port, LED3_Pin);
    break;
  default:
    HAL_GPIO_TogglePin(LED4_GPIO_Port, LED4_Pin);
    break;
  }
}
#define TOGGLE_LED(i) toggleLed(i)
#endif

/* Problem: five periodic tasks (0.5 s, 1 s, 1.5 s, 2 s, 2.5 s) */
void Task_LED0(void) {
  TOGGLE_LED(0);
  Log_Time("LED0 (0.5 s)");
}
void Task_LED1(void) {
  TOGGLE_LED(1);
  Log_Time("LED1 (1 s)");
}
void Task_LED2(void) {
  TOGGLE_LED(2);
  Log_Time("LED2 (1.5 s)");
}
void Task_LED3(void) {
  TOGGLE_LED(3);
  Log_Time("LED3 (2 s)");
}
void Task_LED4(void) {
  TOGGLE_LED(4);
  Log_Time("LED4 (2.5 s)");
}

/* Demonstration: one-shot timeouts registered before the main loop */
void Task_OnceA(void) { Log_Time("ONESHOT A (delay 1.2 s)"); }
void Task_OnceB(void) { Log_Time("ONESHOT B (delay 2.4 s)"); }
void Task_OnceC(void) { Log_Time("ONESHOT C (delay 3.3 s)"); }


static uint32_t fastTaskId = NO_TASK_ID;

void Task_10ms(void) { Log_Time("T10"); }
void Task_FastStop(void) {
  SCH_Delete_Task(fastTaskId); /* uses SCH_Delete_Task */
  Log_Time("T10 deleted by SCH_Delete_Task");
}
void Task_FastStart(void) {
  fastTaskId = SCH_Add_Task(Task_10ms, MS_TO_TICKS(10), MS_TO_TICKS(10));
  SCH_Add_Task(Task_FastStop, MS_TO_TICKS(10000),
               0); /* the window lasts 10 s: 100 callbacks */
  Log_Time("T10 started (SCH_Add_Task from a task)");
}

void Tasks_Register(void) {
  SCH_Add_Task(Task_LED0, MS_TO_TICKS(500), MS_TO_TICKS(500));
  SCH_Add_Task(Task_LED1, MS_TO_TICKS(1000), MS_TO_TICKS(1000));
  SCH_Add_Task(Task_LED2, MS_TO_TICKS(1500), MS_TO_TICKS(1500));
  SCH_Add_Task(Task_LED3, MS_TO_TICKS(2000), MS_TO_TICKS(2000));
  SCH_Add_Task(Task_LED4, MS_TO_TICKS(2500), MS_TO_TICKS(2500));

  SCH_Add_Task(Task_OnceA, MS_TO_TICKS(1200),
               0); /* long enough to enter the loop first */
  SCH_Add_Task(Task_OnceB, MS_TO_TICKS(2400), 0);
  SCH_Add_Task(Task_OnceC, MS_TO_TICKS(3300), 0);

  SCH_Add_Task(Task_FastStart, MS_TO_TICKS(5000), 0);
}
