#include <iostream>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "HELLO_WORLD";

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Hello World from ESP32-S3!");
    ESP_LOGI(TAG, "Running on FreeRTOS with C++");

    while (1) {
        ESP_LOGI(TAG, "Tick - FreeRTOS scheduler active");
        vTaskDelay(pdMS_TO_TICKS(5000));  // 5 second delay
    }
}
