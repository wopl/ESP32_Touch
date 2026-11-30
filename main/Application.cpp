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
constexpr TickType_t CLOCK_UPDATE_INTERVAL = pdMS_TO_TICKS(1000);
}

void Application::run()
{
    ESP_ERROR_CHECK(display_.initialize());
    ESP_ERROR_CHECK(screenManager_.initialize(display_));

    const esp_err_t wifiError = wifiManager_.initialize();
    if (wifiError != ESP_OK) {
        ESP_LOGE(TAG, "Wi-Fi initialization failed: %s", esp_err_to_name(wifiError));
    }

    ESP_LOGI(TAG, "Hello World from ESP32-S3!");
    ESP_LOGI(TAG, "Running on FreeRTOS with C++");

    bool timeInitializationFailed = false;
    while (true) {
        if (wifiManager_.isConnected() && !timeService_.isInitialized() &&
            !timeInitializationFailed) {
            const esp_err_t timeError = timeService_.initialize();
            if (timeError != ESP_OK) {
                ESP_LOGE(TAG, "Time service initialization failed: %s",
                         esp_err_to_name(timeError));
                timeInitializationFailed = true;
            }
        }

        char timeText[16] = {};
        char dateText[32] = {};
        const char* displayedTime = "Wi-Fi unavailable";

        if (timeInitializationFailed) {
            displayedTime = "Time service failed";
        } else if (timeService_.isInitialized()) {
            const esp_err_t timeError =
                timeService_.getLocalDateTime(timeText, sizeof(timeText),
                                              dateText, sizeof(dateText));
            if (timeError == ESP_OK) {
                displayedTime = timeText;
            } else if (timeError == ESP_ERR_INVALID_STATE) {
                displayedTime = "Synchronizing time...";
            } else {
                ESP_LOGE(TAG, "Could not read local time: %s",
                         esp_err_to_name(timeError));
                displayedTime = "Time unavailable";
            }
        } else if (wifiManager_.isInitialized()) {
            displayedTime = wifiManager_.isConnected()
                                ? "Starting time service..."
                                : "Connecting to Wi-Fi...";
        }

        ESP_ERROR_CHECK(screenManager_.updateClock(display_, displayedTime, dateText));
        vTaskDelay(CLOCK_UPDATE_INTERVAL);
    }
}
