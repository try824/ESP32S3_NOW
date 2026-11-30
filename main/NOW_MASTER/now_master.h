#pragma once
#include <stdint.h>

#define NOW_CHANNEL       1    // 信道，5个设备都要选择相同的信道
#define NOW_COUNT   5          // 5个设备

#define MY_NODE_ID        3    // 我的节点ID
#define NOW_MSG_TEXT    0x01   // 文本消息

/* 消息结构 */
typedef struct {
    uint8_t type;        // 消息类型
    uint8_t src_id;      // 发送者编号 (1~5)
    uint8_t dst_id;      // 接收者编号 (1~5)，0 表示广播
    uint8_t payload_len; // 数据长度
    uint8_t payload[32]; // 数据内容
} now_msg_t;

void esp_now_node_init(void); 
void esp_now_send_to(uint8_t dst_id, const uint8_t *data, uint8_t len); // 发给某一台
void esp_now_send_to_all(const uint8_t *data, uint8_t len);             // 广播给其他所有设备   