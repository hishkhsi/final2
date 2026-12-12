#ifndef ESTOP_H
#define ESTOP_H

void EStopInit();       // 上电即 STOP
void EStopTask1ms();    // 状态机 → 闸门 → BUS_OUT

#endif
