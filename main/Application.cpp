// #############################################################################
// ##                                                                         ##
// ## Application.cpp                          (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "Application.hpp"

#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
constexpr char TAG[] = "HELLO_WORLD";
}

void Application::run()
{
    ESP_ERROR_CHECK(display_.initialize());
    ESP_ERROR_CHECK(screenManager_.initialize(display_));

    ESP_LOGI(TAG, "Hello World from ESP32-S3!");
    ESP_LOGI(TAG, "Running on FreeRTOS with C++");

    while (true) {
        ESP_LOGI(TAG, "Tick - FreeRTOS scheduler active");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
