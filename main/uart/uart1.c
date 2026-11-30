#include "uart1.h"
#include <string.h>
#include "driver/uart.h"
static void tjc_send(const char *cmd); // 发送指令

void uart1_init(void)
{
    uart_config_t uart_conf = {
        .baud_rate  = UART1_BAUD_RATE,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    // 配置参数
    uart_param_config(UART_NUM_1, &uart_conf);

    // 绑定引脚：TX=GPIO17, RX=GPIO18（RTS/CTS 不启用）
    uart_set_pin(UART_NUM_1, UART1_TX_GPIO, UART1_RX_GPIO,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    // 安装驱动（不需要事件队列，传 NULL）
    uart_driver_install(UART_NUM_1, UART1_RX_BUF_SIZE, UART1_TX_BUF_SIZE,
                        0, NULL, 0);
}

static int uart1_send(const uint8_t *data, int len)
{
    return uart_write_bytes(UART_NUM_1, data, len);
}

static void tjc_send(const char *cmd)
{
    static const uint8_t end[3] = {0xFF, 0xFF, 0xFF};
    uart1_send((const uint8_t *)cmd, strlen(cmd));   // 指令文本
    uart1_send(end, 3);
}