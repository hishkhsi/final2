#ifndef RCC_H
#define RCC_H

#include <stdint.h>

#define SBUS_LEN 25

// 遥控原始读数
typedef struct
{
    int16_t rocker_r_0;             // CH0 右横
    int16_t rocker_r_1;             // CH1 右纵
    int16_t rocker_l_1;             // CH2 左纵
    int16_t rocker_l_0;             // CH3 左横
    int16_t SWA;                    // CH6
    int16_t SWB;
    int16_t SWC;
    int16_t SWD;
    int16_t VRA;
    int16_t VRB;
    uint8_t error_protect;          // 1=失控保护
    uint8_t byte_lose;              // 1=丢帧
} RC_ctrl_t;

void RemoteControlInit();
uint8_t RemoteControlOnline();      // 100ms 内收到过帧
void RemoteControlParse(uint8_t *p);
void RccPublish();                  // 发布 BUS_RC

#endif
