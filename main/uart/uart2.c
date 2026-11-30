#include "uart2.h"
#include <string.h>
#include "esp_log.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

UART2_Data_t  frame;
static QueueHandle_t uart2_queue = NULL;//串口二接收队列
static const char *TAG = "uart2";

static void uart2_event_task(void *arg);
static void uart2_feed_data(const uint8_t *chunk, int chunk_len);

void uart2_init(void)
{
    uart_config_t uart2_conf = {
        
        .baud_rate  = UART2_BAUDRATE,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT, //UART_SCLK_APB,
    };
    //开始配置
    uart_param_config(UART_NUM_2, &uart2_conf); 
    //绑定引脚：TX=GPIO10, RX=GPIO11（RTS/CTS 不启用）
    uart_set_pin(UART_NUM_2, UART2_TX_PIN, UART2_RX_PIN,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    
    //事件驱动，当有数据的时候，会唤醒uart2_event_task任务，把数据放到队列中
    uart_driver_install(UART_NUM_2, UART2_RX_BUF_SIZE, UART2_TX_BUF_SIZE,
                        20, &uart2_queue, 0);

    //启用模式检测，检测到0x55时，会唤醒uart2_event_task任务，这个暂时还没有用到
    uart_enable_pattern_det_baud_intr(UART_NUM_2, 0x55, 1, 9, 0, 0);
    uart_pattern_queue_reset(UART_NUM_2, 20);

    //启动接收任务
    xTaskCreate(uart2_event_task, "uart2_event_task", 2048, NULL, 5, NULL);   
}

static void uart2_event_task(void *arg)
{
    uart_event_t event;
    uint8_t dtmp[128];
    int n;

    while (1) {
        // 阻塞等待事件，有数据/异常时会被唤醒
        if (xQueueReceive(uart2_queue, &event, portMAX_DELAY)) {
            switch (event.type) {
                case UART_DATA:
                    // 把本次到达的数据全部读出来（timeout=0，不阻塞）
                    while ((n = uart_read_bytes(UART_NUM_2, dtmp, sizeof(dtmp), 0)) > 0) {
                        uart2_feed_data(dtmp, n);  // 只喂实际读到的 n 个字节
                    }
                    break;

                case UART_FIFO_OVF:
                case UART_BUFFER_FULL:
                    // 接收溢出/缓冲区满：清空并重新同步
                    uart_flush_input(UART_NUM_2);
                    xQueueReset(uart2_queue);
                    break;
                case UART_PATTERN_DET: {
                    // 取出 0x55 在缓冲区中的位置；位置暂不使用，
                    // 但仍需弹出，避免 pattern 队列被塞满
                    uart_pattern_pop_pos(UART_NUM_2);
                    break;
                }
                default:
                    break;
            }
        }
    }
}

// 累积缓冲区 + 帧扫描，逻辑和你原来基本一致
static void uart2_feed_data(const uint8_t *chunk, int chunk_len)
{
    static uint8_t buf[64];
    static int    len = 0;
    
    // 1. 追加新数据
    if (len + chunk_len > (int)sizeof(buf)) {
        // 放不下：丢弃旧的，重新对齐
        len = 0;
    }
    memcpy(buf + len, chunk, chunk_len);
    len += chunk_len;

    // 2. 扫描帧头 0x55
    for (int i = 0; i + (int)sizeof(UART2_Data_t) <= len; i++) {
        if (buf[i] == UART2_FRAME_HEADER) {
            memcpy(&frame, &buf[i], sizeof(UART2_Data_t));

            // 打印收到的这一帧数据，这个到时候改成陶晶驰的格式
            ESP_LOGI(TAG, "id=%d p=%d t=%d h=%d l=%d RGB(%d,%d,%d) m(%d,%d,%d) s(%d,%d,%d)",
                     frame.node_id,
                     frame.pressure, frame.temperature, frame.humidity, frame.light,
                     frame.RGB[0], frame.RGB[1], frame.RGB[2],
                     frame.motor_en, frame.motor_dir, frame.motor_speed,
                     frame.step_motor_en, frame.step_motor_dir, frame.step_motor_speed);

            int consumed = i + (int)sizeof(UART2_Data_t);
            memmove(buf, buf + consumed, len - consumed);
            len -= consumed;
            i = -1;   // 重新从头扫（因为 memmove 后内容前移了）
        }
    }
}