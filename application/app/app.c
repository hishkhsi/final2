#include "app.h"
#include "bus.h"
#include "app_types.h"
#include "motor.h"
#include "estop.h"
#include "tim.h"
#include "rcc.h"
#include "map.h"
#include "chassis.h"
#include "pid_task.h"

// TIM6 1ms 控制环
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    CurCmd_t o = {0};       // 无输出时发 0
    if (htim != &htim6)
    {
        return;
    }

    RccPublish();
    MapTask1ms();
    MotorTask1ms();
    ChassisTask1ms();
    PidTask1ms();
    EStopTask1ms();
    if (BusHad(BUS_OUT))
    {
        BusRead(BUS_OUT, &o, sizeof(o));
    }
    MotorSend(&o);
}

void AppInit()
{
    BusInit();
    MotorInit();
    RemoteControlInit();
    EStopInit();
    PidTaskInit();
    HAL_TIM_Base_Start_IT(&htim6);
}
