#include "map.h"
#include "bus.h"
#include "app_types.h"

#define ROCKER_MAX    784.0f    // 满量程
#define ROC_DEADZONE    60      // 死区
#define VX_MAX         1.2f     // m/s
#define VY_MAX         1.2f     // m/s
#define WZ_MAX         2.5f     // rad/s

#define VX_SIGN  1.0f
#define VY_SIGN  -1.0f          // O 型辊，横移镜像
#define WZ_SIGN  -1.0f          // 旋转镜像

// 原始值 → 物理量
static float MapAxis(int16_t raw, float vmax)
{
    float t;
    if (raw > -ROC_DEADZONE && raw < ROC_DEADZONE)
    {
        return 0.0f;
    }
    t = (float)raw / ROCKER_MAX;
    if (t > 1.0f)  { t = 1.0f; }
    if (t < -1.0f) { t = -1.0f; }
    return t * vmax;
}

void MapTask1ms()
{
    RcData_t     rc;
    ChassisCmd_t cmd;

    if (BusHad(BUS_RC) == 0) { return; }
    BusRead(BUS_RC, &rc, sizeof(rc));

    cmd.vx = MapAxis(rc.ly, VX_MAX) * VX_SIGN;
    cmd.vy = MapAxis(rc.lx, VY_MAX) * VY_SIGN;
    cmd.wz = MapAxis(rc.rx, WZ_MAX) * WZ_SIGN;
    cmd.estop = 0;

    BusWrite(BUS_CMD, &cmd, sizeof(cmd));
}
