#include "LED.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

static void LED_Task(void *pvParameters)
{
    while (1)
    {
        gpio_set_level(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(LED_PERIOD));
        gpio_set_level(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(LED_PERIOD));
    }
}

void LED_Init(void)
{
    gpio_config_t io_cong ={
        .pin_bit_mask = (1ULL << LED_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_cong);
    gpio_set_level(LED_PIN, 0); // 初始状态为灭

    xTaskCreatePinnedToCore(LED_Task, "LED_Task", 2048, NULL, 5, NULL, 0);
}