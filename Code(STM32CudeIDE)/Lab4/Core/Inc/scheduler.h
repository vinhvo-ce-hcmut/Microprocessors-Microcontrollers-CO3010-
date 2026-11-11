#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include <stdint.h>

#define SCH_MAX_TASKS          16
#define NO_TASK_ID             0
#define TICK_MS                10                  /* TIM2 interrupt period */
#define MS_TO_TICKS(ms)        ((ms) / TICK_MS)

#define RETURN_NORMAL          0
#define RETURN_ERROR           1
#define ERROR_SCH_TOO_MANY_TASKS     1
#define ERROR_SCH_CANNOT_DELETE_TASK 2

extern uint8_t Error_code_G;

void     SCH_Init(void);
void     SCH_Update(void);                         /* call from the 10 ms timer ISR (O(1)) */
void     SCH_Dispatch_Tasks(void);                 /* call from the super loop            */
uint32_t SCH_Add_Task(void (*pFunction)(void), uint32_t DELAY, uint32_t PERIOD);  /* ticks */
uint8_t  SCH_Delete_Task(uint32_t taskID);
uint32_t get_time(void);                           /* ms since SCH_Init, 10 ms resolution */

#endif /* INC_SCHEDULER_H_ */
