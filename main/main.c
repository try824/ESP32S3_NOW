#include <stdio.h>
#include "LED.h"
#include "uart1.h"
#include "uart2.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "now_master.h"
void app_main(void)
{
    LED_Init();
    uart1_init();
    uart2_init();
    esp_now_node_init();
    while (1)
    {
        vTaskDelay(500);
    }
}