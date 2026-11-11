#ifndef INC_LOG_H_
#define INC_LOG_H_

#include <stdint.h>

#define LOG_LINES 64

void Log_Time(const char *tag);
void Log_Flush(void);
uint32_t Log_Dropped(void);

#endif /* INC_LOG_H_ */

