#pragma once
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

//串口2初始化
#define UART2_BAUDRATE 115200
#define UART2_TX_PIN 10
#define UART2_RX_PIN 11
#define UART2_RX_BUF_SIZE 1024
#define UART2_TX_BUF_SIZE 1024
#define UART2_FRAME_HEADER 0x55    // 帧头

typedef struct __attribute__((packed))
{
    uint8_t  header;          // 帧头
    uint8_t  node_id;         // 节点ID

    uint16_t pressure;        // 压力
    uint16_t temperature;     // 温度
    uint16_t humidity;        // 湿度
    uint16_t light;           // 光照

    uint8_t  RGB[3];          // RGB值

    // 直流电机控制
    uint8_t  motor_en;        // 电机开关：0=关，1=开
    uint8_t  motor_dir;       // 电机方向：0=正转，1=反转（按你定义）
    uint16_t motor_speed;     // 电机速度

    // 步进电机控制
    uint8_t  step_motor_en;   // 步进电机开关：0=关，1=开
    uint8_t  step_motor_dir;  // 步进电机方向：0=正转，1=反转
    uint16_t step_motor_speed;// 步进电机速度

} UART2_Data_t;

extern UART2_Data_t  frame; // 串口2接收的数据

void uart2_init(void);