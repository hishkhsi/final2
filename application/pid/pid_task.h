#ifndef PID_TASK_H
#define PID_TASK_H

void PidTaskInit();     // 四路 PIDInit
void PidTask1ms();      // → BUS_CUR
void PidReset();        // 清积分

#endif
