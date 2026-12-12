#include "pid_task.h"
#include "pid.h"
#include "bus.h"
#include "app_types.h"
#include "chassis.h"

#define CUR_LIMIT 10000.0f      // 电流上限
#define LAB_STAGE 3             // 1=恒发0  2=固定小电流  3=闭环
#define STAGE_CUR 600           // 第 2 档电流

static PIDInstance spd[4];      // 四路速度环

void PidTaskInit()
{
    PID_Init_Config_s cfg = {
        .Kp            = 1.4f,
        .Ki            = 1.0f,
        .Kd            = 0.0f,
        .MaxOut        = CUR_LIMIT,
        .IntegralLimit = 3000.0f,
    };
    for (uint8_t i = 0; i < 4; i++)
    {
        PIDInit(&spd[i], &cfg, 0.001f);     // dt = 1ms
    }
}

void PidTask1ms()
{
    CurCmd_t  out;
#if LAB_STAGE == 1
    out.cur[0] = 0; out.cur[1] = 0; out.cur[2] = 0; out.cur[3] = 0;
    BusWrite(BUS_CUR, &out, sizeof(out));
    return;
#elif LAB_STAGE == 2
    out.cur[0] = STAGE_CUR; out.cur[1] = STAGE_CUR;
    out.cur[2] = STAGE_CUR; out.cur[3] = STAGE_CUR;
    BusWrite(BUS_CUR, &out, sizeof(out));
    return;
#endif
    MotorFb_t fb;
    if (BusHad(BUS_MOTOR) == 0) { return; }
    BusRead(BUS_MOTOR, &fb, sizeof(fb));
    for (uint8_t i = 0; i < 4; i++)
    {
        if (fb.online[i] == 0) { out.cur[i] = 0; continue; }    // 掉线不闭环
        out.cur[i] = (int16_t)PIDCalculate(&spd[i], (float)fb.rpm[i], ChassisRef(i));
    }
    BusWrite(BUS_CUR, &out, sizeof(out));
}

// estop 调用，清积分
void PidReset()
{
    for (uint8_t i = 0; i < 4; i++) { PIDClear(&spd[i]); }
}
