#include "motor.h"
#include "can.h"
#include "bus.h"
#include <string.h>

#define MOTOR_NUM 4
#define MOTOR_ONLINE_MS 100     // 掉线判定 ms

static const uint32_t rx_ids[MOTOR_NUM]={0x201,0x202,0x203,0x204};   // 0/1/2/3 = FL/FR/RL/RR

static MotorFb_t fb;                    // 反馈
static uint32_t rx_tick[MOTOR_NUM];     // 各电机最近一帧时刻
static uint8_t  rx_seen[MOTOR_NUM];     // 收到过至少一帧
static CAN_TxHeaderTypeDef txconf;
static uint32_t tx_mailbox;

void MotorInit()
{
    CAN_FilterTypeDef f = {0};

    txconf.StdId = 0x200;
    txconf.IDE   = CAN_ID_STD;
    txconf.RTR   = CAN_RTR_DATA;
    txconf.DLC   = 8;

    f.FilterBank           = 0;
    f.FilterMode           = CAN_FILTERMODE_IDLIST;
    f.FilterScale          = CAN_FILTERSCALE_16BIT;
    f.FilterFIFOAssignment = CAN_FILTER_FIFO1;
    f.FilterActivation     = CAN_FILTER_ENABLE;

    // 16 位列表模式：四个寄存器各装一个 ID
    f.FilterIdHigh     = (uint32_t)(0x201 << 5);
    f.FilterIdLow      = (uint32_t)(0x202 << 5);
    f.FilterMaskIdHigh = (uint32_t)(0x203 << 5);
    f.FilterMaskIdLow  = (uint32_t)(0x204 << 5);

    HAL_CAN_ConfigFilter(&hcan1, &f);
    HAL_CAN_Start(&hcan1);
    HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO1_MSG_PENDING);
}

// 刷新在线标志 → BUS_MOTOR
void MotorTask1ms()
{
    for (uint8_t i = 0; i < MOTOR_NUM; i++)
    {
        fb.online[i] = (rx_seen[i] && (HAL_GetTick() - rx_tick[i]) < MOTOR_ONLINE_MS) ? 1 : 0;
    }
    BusWrite(BUS_MOTOR, &fb, sizeof(fb));
}

void MotorSend(const CurCmd_t *c)
{
    uint8_t buf[8];
    uint16_t raw;
    if(HAL_CAN_GetTxMailboxesFreeLevel(&hcan1)==0)
    {
        return;
    }
    for(uint8_t i=0;i<MOTOR_NUM;i++)
    {
        raw=(uint16_t)c->cur[i];
        buf[2 * i]     = (uint8_t)(raw >> 8);       // 大端
        buf[2 * i + 1] = (uint8_t)(raw & 0xFF);
    }
    HAL_CAN_AddTxMessage(&hcan1, &txconf, buf, &tx_mailbox);
}

// 接收回调
void HAL_CAN_RxFifo1MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef hdr;
    uint8_t             b[8];

    while (HAL_CAN_GetRxFifoFillLevel(hcan, CAN_RX_FIFO1))
    {
        HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO1, &hdr, b);

        for (uint8_t i = 0; i < MOTOR_NUM; i++)
        {
            if (hdr.StdId != rx_ids[i]) { continue; }

            fb.rpm[i]    = (int16_t)((b[2] << 8) | b[3]);
            fb.cur[i]    = 0.9f * fb.cur[i] + 0.1f * (float)(int16_t)((b[4] << 8) | b[5]);  // 低通 α=0.1
            rx_tick[i]   = HAL_GetTick();
            rx_seen[i]   = 1;
            break;
        }
    }
}
