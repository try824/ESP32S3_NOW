#include "now_master.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "uart2.h"

static const char *TAG = "ESP-NOW_MASTER";

static const uint8_t all_macs[NOW_COUNT][6] = {
    { 0x80, 0xB5, 0x4E, 0xD7, 0xF5, 0x90 },  // 节点 1
    { 0x84, 0xc7, 0xbb, 0x4c, 0x7a, 0x6c },  // 节点 2
    { 0x84, 0xc7, 0xbb, 0x4c, 0x7a, 0x14 },  // 节点 3
    { 0x7c, 0x0c, 0x5f, 0x5d, 0x18, 0x88 },  // 节点 4
    { 0x84, 0xc7, 0xbb, 0x4c, 0x7a, 0x70 },  // 节点 5
}; // 所有节点的 MAC 地址

static QueueHandle_t s_recv_queue; // 接收队列

/* 发送完成回调：系统自动调用，告诉你发没发出去 */
static void send_cb(const esp_now_send_info_t *tx_info, esp_now_send_status_t status)
{
    if (status != ESP_NOW_SEND_SUCCESS) {
        ESP_LOGW(TAG, "发送失败");
    }
}

/* 接收回调：收到别人发来的数据时自动调用 */
static void recv_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    // 1. 数据合法性检查
    if (data == NULL || len < (int)sizeof(now_msg_t)) {
        return;
    }

    // 2. 拷贝到本地（data 是回调临时指针，必须拷出来）
    now_msg_t msg;
    memcpy(&msg, data, sizeof(msg));

    // 3. 扔进队列，让任务去处理（回调里尽量只做入队）
    xQueueSend(s_recv_queue, &msg, 0);
}

static void recv_task(void *arg)
{
    now_msg_t msg;//消息结构体
    while (1) {
        if (xQueueReceive(s_recv_queue, &msg, portMAX_DELAY) == pdTRUE) {
            // 检测触发命令 0xA5 0x5A
            if (msg.payload_len >= 2 && msg.payload[0] == 0xA5 && msg.payload[1] == 0x5A) {
                esp_now_send_to(1, (const uint8_t *)&frame, sizeof(frame));
                ESP_LOGI(TAG, "收到触发命令，向节点1发送frame结构体");
                continue;   // 命令不按文本打印，直接跳到下一条
            }
            ESP_LOGI(TAG, "收到节点 %d 的消息: %.*s",
                     msg.src_id, msg.payload_len, msg.payload);
        }
    }
}

/**
 * @brief ESP-NOW节点初始化函数
 * 该函数用于初始化ESP-NOW通信所需的各项配置，包括NVS存储、网络接口、
 * WiFi模式设置、ESP-NOW初始化、对等节点添加以及任务创建等。
 */
void esp_now_node_init(void)
{
    //1.系统初始化
    ESP_ERROR_CHECK(nvs_flash_init());// 初始化NVS存储，用于保存配置数据
    ESP_ERROR_CHECK(esp_netif_init());// 初始化网络接口，为网络通信做准备
    ESP_ERROR_CHECK(esp_event_loop_create_default());// 创建事件循环

    //2.WiFi（STA 模式，仅用于 ESP-NOW，不连路由器）
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_channel(NOW_CHANNEL, WIFI_SECOND_CHAN_NONE));

    // 3. ESP-NOW + 注册回调
    ESP_ERROR_CHECK(esp_now_init());//初始化 ESP-NOW
    ESP_ERROR_CHECK(esp_now_register_send_cb(send_cb));//发送回调注册
    ESP_ERROR_CHECK(esp_now_register_recv_cb(recv_cb));//接收回调注册

    //4.把"除自己以外"的设备都加为 peer
    for (int i = 0; i < NOW_COUNT; i++) {
        if (i + 1 == MY_NODE_ID) {          
            continue;      // 跳过自己
        }
        esp_now_peer_info_t peer = {0};// 初始化 peer 结构体为 0
        memcpy(peer.peer_addr, all_macs[i], 6);// 复制 peer_addr 字段
        peer.channel = NOW_CHANNEL;// 设置信道
        peer.ifidx = WIFI_IF_STA;// 设置接口索引为 STA 模式
        peer.encrypt = false;// 关闭加密
        if (esp_now_add_peer(&peer) == ESP_OK) {
            ESP_LOGI(TAG, "添加节点 %d 成功", i + 1);
        } else {
            ESP_LOGW(TAG, "添加节点 %d 失败", i + 1);
        }
    }
    // 5. 创建接收队列和任务
    s_recv_queue = xQueueCreate(10, sizeof(now_msg_t));// 创建接收队列
    xTaskCreate(recv_task, "recv_task", 4096, NULL, 5, NULL);// 创建接收任务
    ESP_LOGI(TAG, "节点 %d 初始化完成", MY_NODE_ID);

}

/* 发给指定编号的一台设备
 * @param dst_id 目标节点ID
 * @param data 要发送的数据
 * @param len 数据长度
 */
void esp_now_send_to(uint8_t dst_id, const uint8_t *data, uint8_t len)
{
    if (dst_id < 1 || dst_id > NOW_COUNT || dst_id == MY_NODE_ID) return;
    if (len > 32) return;

    now_msg_t msg = {0};//初始化消息结构体
    msg.type = NOW_MSG_TEXT;//消息类型
    msg.src_id = MY_NODE_ID; // 自动填上"我是谁"
    msg.dst_id = dst_id;// 发给谁
    msg.payload_len = len;// 消息长度
    memcpy(msg.payload, data, len);// 消息内容

    esp_now_send(all_macs[dst_id - 1], (uint8_t *)&msg, sizeof(msg));// 发送消息
}

/* 广播给除自己以外的所有设备 
 * @param data 要发送的数据
 * @param len 数据长度
 */
void esp_now_send_to_all(const uint8_t *data, uint8_t len)
{
    for (int i = 1; i <= NOW_COUNT; i++) {
        if (i == MY_NODE_ID) continue;
        esp_now_send_to(i, data, len);
    }
}