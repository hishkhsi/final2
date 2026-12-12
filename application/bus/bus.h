#ifndef BUS_H
#define BUS_H

#include <stdint.h>

#define BUS_NODE_MAX 8          // 节点池容量
#define BUS_BUF_LEN  32         // 每槽载荷上限

// 槽编号
enum
{
    BUS_RC = 0,
    BUS_CMD,
    BUS_MOTOR,
    BUS_CUR,
    BUS_OUT
};

// 数据槽
typedef struct BusNode
{
    struct BusNode *next;
    uint8_t id;
    uint8_t len;                // 有效字节数
    uint8_t buf[BUS_BUF_LEN];   // 载荷
} BusNode;

void    BusInit();                                           // 建链表
void    BusWrite(uint8_t id, const void *src, uint8_t n);    // 写槽
void    BusRead(uint8_t id, void *dst, uint8_t n);           // 读槽
uint8_t BusHad(uint8_t id);                                  // 槽是否有数据

#endif
