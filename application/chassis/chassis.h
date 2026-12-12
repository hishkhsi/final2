#ifndef CHASSIS_H
#define CHASSIS_H

#include <stdint.h>

void  ChassisTask1ms();         // 逆解 → ref[4]
float ChassisRef(uint8_t i);    // 第 i 路目标 rpm

#endif
