#ifndef MOTOR_H
#define MOTOR_H

#include "app_types.h"

void MotorInit();                       // 滤波器 + Start + 开中断
void MotorTask1ms();                    // 刷新在线标志 → BUS_MOTOR
void MotorSend(const CurCmd_t *c);       // 0x200 发四路

#endif
