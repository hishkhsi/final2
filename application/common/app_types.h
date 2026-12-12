#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdint.h>

// 遥控解析结果
typedef struct
{
    int16_t lx;         // 左横 ±784
    int16_t ly;         // 左纵 ±784
    int16_t rx;         // 右横 ±784
    int16_t sw;         // 拨杆
    uint8_t online;     // 1=在线
} RcData_t;

// 底盘速度指令
typedef struct
{
    float   vx;         // 前 m/s
    float   vy;         // 左 m/s
    float   wz;         // 逆时针 rad/s
    uint8_t estop;      // 保留
} ChassisCmd_t;

// 四电机反馈
typedef struct
{
    int16_t rpm[4];     // 转子 rpm
    float   cur[4];     // 滤波电流
    uint8_t online[4];  // 在线
} MotorFb_t;

// 电流指令
typedef struct
{
    int16_t cur[4];     // -10000..10000
} CurCmd_t;

#endif
