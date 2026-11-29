#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "bsp/display.h"
#include "bsp/esp-bsp.h"
#include "lvgl.h"

static const char *TAG = "HELLO_WORLD";

extern "C" void app_main(void)
{
    lv_display_t *display = bsp_display_start();
    if (display == nullptr) {
        ESP_LOGE(TAG, "Failed to initialize the display");
        abort();
    }

    bsp_display_lock(0);

    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x101820), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t *message = lv_label_create(screen);
    if (message == nullptr) {
        bsp_display_unlock();
        ESP_LOGE(TAG, "Failed to create the Hello World label");
        abort();
    }
    lv_label_set_text(message, "Hello, World!");
    lv_obj_set_style_text_color(message, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(message, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_center(message);

    bsp_display_unlock();

    ESP_LOGI(TAG, "Hello World from ESP32-S3!");
    ESP_LOGI(TAG, "Running on FreeRTOS with C++");

    while (1) {
        ESP_LOGI(TAG, "Tick - FreeRTOS scheduler active");
        vTaskDelay(pdMS_TO_TICKS(5000));  // 5 second delay
    }
}
