#include "rcc.h"
#include "usart.h"
#include "bus.h"
#include "app_types.h"

#define SBUS_OFFLINE_MS 100     // 在线判定 ms

static uint8_t buf[SBUS_LEN];           // 原始帧
static volatile RC_ctrl_t rc_data;      // 解析结果
static volatile uint32_t sbus_tick;     // 上次收帧时刻
static int16_t CH[10];                  // 十个通道

static void rc_map();

void RemoteControlInit()
{
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3,buf,SBUS_LEN);
    __HAL_DMA_DISABLE_IT(huart3.hdmarx,DMA_IT_HT);
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART3)
    {
        if (Size == SBUS_LEN && buf[0] == 0x0F)
        {
            RemoteControlParse(buf);
            sbus_tick = HAL_GetTick();
        }
        RemoteControlInit();
    }
}

uint8_t RemoteControlOnline()
{
    return (HAL_GetTick() - sbus_tick) < SBUS_OFFLINE_MS;
}

void RemoteControlParse(uint8_t *p)
{
    uint32_t acc = 0;        // 位累积
    uint8_t  bits = 0;       // 已累积位数
    uint8_t  i = 0;          // 已切通道数

    for (uint8_t b = 1; b <= 22 && i < 10; b++)
    {
        acc |= (uint32_t)p[b] << bits;
        bits += 8;

        while (bits >= 11 && i < 10)
        {
            uint16_t raw = (uint16_t)(acc & 0x07FF);
            CH[i] = (int16_t)raw - 1024;
            i++;
            acc >>= 11;
            bits -= 11;
        }
    }

    rc_map();

    rc_data.byte_lose     = (p[23] & 0x04) ? 1 : 0;
    rc_data.error_protect = (p[23] & 0x08) ? 1 : 0;
}

static void rc_map()
{
    rc_data.rocker_r_0 = CH[0];
    rc_data.rocker_r_1 = CH[1];
    rc_data.rocker_l_1 = CH[2];
    rc_data.rocker_l_0 = CH[3];

    rc_data.VRA        = CH[4];
    rc_data.VRB        = CH[5];

    rc_data.SWA        = CH[6];
    rc_data.SWB        = CH[7];
    rc_data.SWC        = CH[8];
    rc_data.SWD        = CH[9];
}

void RccPublish()
{
    RcData_t d;
    d.lx     = rc_data.rocker_l_0;      // CH3
    d.ly     = rc_data.rocker_l_1;      // CH2
    d.rx     = rc_data.rocker_r_0;      // CH0
    d.sw     = rc_data.SWA;             // CH6
    d.online = RemoteControlOnline();
    BusWrite(BUS_RC, &d, sizeof(d));
}
