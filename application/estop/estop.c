#include "estop.h"
#include "bus.h"
#include "app_types.h"
#include "pid_task.h"
#include "main.h"

#define ESTOP_SW_DOWN   (-852)      // 最下一档读数
#define ESTOP_SW_TOL    400         // 判档半宽
#define CUR_LIMIT    10000.0f       // 电流上限
#define RAMP_MS         300         // 解除爬升 ms

// 状态机
typedef enum
{
    ES_IDLE = 0,                    // 正常
    ES_STOP,                        // 急停
    ES_RECOVER                      // 解除中
} EStop_t;

static EStop_t  es;
static uint32_t es_ms;
static uint8_t  inited;
static float    ramp;               // 0..1 恢复系数

void EStopInit()
{
    es = ES_STOP;                   // 上电即急停
    ramp = 0.0f;
    es_ms = 0;
    inited = 1;
}

// 拨杆在最下一档
static uint8_t SwIsDown(int16_t sw)
{
    return (sw > ESTOP_SW_DOWN - ESTOP_SW_TOL && sw < ESTOP_SW_DOWN + ESTOP_SW_TOL) ? 1 : 0;
}

// 限斜率
static float Slew(float cur, float tgt, float step)
{
    if (tgt > cur + step) { return cur + step; }
    if (tgt < cur - step) { return cur - step; }
    return tgt;
}

void EStopTask1ms()
{
    RcData_t     rc;
    CurCmd_t     in;
    CurCmd_t     out;
    if(inited==0) return;
    if(BusHad(BUS_CUR)==0) return;
    if(BusHad(BUS_RC))
    {
        BusRead(BUS_RC,&rc,sizeof(rc));
        if (rc.online == 0)                     // 失联即停
        {
            es = ES_STOP;
            es_ms = HAL_GetTick();
        }
        else if (es == ES_STOP && SwIsDown(rc.sw) == 0)
        {
            es = ES_RECOVER;
            es_ms = HAL_GetTick();
            PidReset();
            ramp = 0.0f;
        }
        else if (es != ES_STOP && SwIsDown(rc.sw))
        {
            es = ES_STOP;
            es_ms = HAL_GetTick();
            PidReset();
        }
    }
    if (es == ES_RECOVER)
    {
        ramp = Slew(ramp, 1.0f, 1.0f / (float)RAMP_MS);
        if (ramp >= 1.0f) { es = ES_IDLE; }
    }
    BusRead(BUS_CUR, &in, sizeof(in));          // 闸门
    for (uint8_t i = 0; i < 4; i++)
    {
        if (es == ES_STOP)
        {
            out.cur[i] = 0;
        }
        else
        {
            float v = (float)in.cur[i] * ramp;
            if (v >  CUR_LIMIT) { v =  CUR_LIMIT; }
            if (v < -CUR_LIMIT) { v = -CUR_LIMIT; }
            out.cur[i] = (int16_t)v;
        }
    }
    BusWrite(BUS_OUT, &out, sizeof(out));
}
