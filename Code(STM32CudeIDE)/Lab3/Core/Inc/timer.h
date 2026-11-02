/*
 * Timer.h
 *
 *  Created on: Oct 20, 2026
 *      Author: Admin
 */

#ifndef INC_TIMER_H_
#define INC_TIMER_H_

void setTimer(int index, int ms);
unsigned char isTimerExpired(int index);   /* tra ve 1 va tu xoa co */
void timerRun(void);                       /* goi trong ngat 10ms   */

#endif /* INC_TIMER_H_ */
