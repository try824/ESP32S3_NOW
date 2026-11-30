#pragma once
#include <stdint.h>

// 串口 1 (UART1) 配置
#define UART1_BAUD_RATE     115200   // 波特率
#define UART1_TX_GPIO       18       // 发送引脚 (TX)
#define UART1_RX_GPIO       17       // 接收引脚 (RX)
#define UART1_RX_BUF_SIZE   1024     // 接收缓冲区大小
#define UART1_TX_BUF_SIZE   1024     // 发送缓冲区大小

// 初始化 UART1
void uart1_init(void);