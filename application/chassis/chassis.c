#include "chassis.h"
#include "bus.h"
#include "app_types.h"

#define WHEEL_D     0.160f      // 轮径 m
#define GEAR_RATIO  19.2032f    // 减速比
#define TRACK_L     0.385f      // 轴距 m
#define TRACK_W     0.335f      // 轮距 m

#define KV          (60.0f * GEAR_RATIO / (3.14159265f * WHEEL_D))   // m/s → rpm
#define RPM_LIMIT   3000.0f     // 上限

static float ref[4];            // 四路目标 rpm，0/1/2/3 = FL/FR/RL/RR
static const float WHEEL_SIGN[4] = {1, -1, 1, -1};  // 装反的轮子翻号

void ChassisTask1ms()
{
    ChassisCmd_t c;
    float k,v1,v2,v3,v4,mx,s;
    if(BusHad(BUS_CMD)==0) return;
    BusRead(BUS_CMD,&c,sizeof(c));
    k=(TRACK_L+TRACK_W)*0.5f;
    v1 = c.vx - c.vy - k * c.wz;        // FL
    v2 = c.vx + c.vy + k * c.wz;        // FR
    v3 = c.vx + c.vy - k * c.wz;        // RL
    v4 = c.vx - c.vy + k * c.wz;        // RR
    mx = (v1 < 0 ? -v1 : v1);
    if ((v2 < 0 ? -v2 : v2) > mx) { mx = (v2 < 0 ? -v2 : v2); }
    if ((v3 < 0 ? -v3 : v3) > mx) { mx = (v3 < 0 ? -v3 : v3); }
    if ((v4 < 0 ? -v4 : v4) > mx) { mx = (v4 < 0 ? -v4 : v4); }
    if (mx * KV > RPM_LIMIT)            // 超限等比缩放
    {
        s  = RPM_LIMIT / (mx * KV);
        v1 *= s; v2 *= s; v3 *= s; v4 *= s;
    }
    ref[0] = v1 * KV;
    ref[1] = v2 * KV;
    ref[2] = v3 * KV;
    ref[3] = v4 * KV;
    for (uint8_t i = 0; i < 4; i++)
    {
        ref[i] *= WHEEL_SIGN[i];
        if (ref[i] >  RPM_LIMIT) { ref[i] =  RPM_LIMIT; }
        if (ref[i] < -RPM_LIMIT) { ref[i] = -RPM_LIMIT; }
    }
}

float ChassisRef(uint8_t i)
{
    return ref[i&0x03];
}
