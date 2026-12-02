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
constexpr char TAG[] = "ESP32Touch";
constexpr TickType_t CLOCK_UPDATE_INTERVAL = pdMS_TO_TICKS(1000);
}

void Application::run()
{
    ESP_ERROR_CHECK(display_.initialize());
    ESP_ERROR_CHECK(cameraStream_.initialize(wifiManager_, weatherArtwork_));
    ESP_ERROR_CHECK(screenManager_.initialize(display_, weatherArtwork_, cameraStream_));

    const esp_err_t wifiError = wifiManager_.initialize();
    if (wifiError != ESP_OK) {
        ESP_LOGE(TAG, "Wi-Fi initialization failed: %s", esp_err_to_name(wifiError));
    }
    const esp_err_t weatherError = weatherService_.initialize(wifiManager_);
    if (weatherError != ESP_OK) {
        ESP_LOGE(TAG, "Weather service initialization failed: %s", esp_err_to_name(weatherError));
    }
    const esp_err_t artworkError = weatherArtwork_.initialize(wifiManager_);
    if (artworkError != ESP_OK) {
        ESP_LOGE(TAG, "Weather artwork initialization failed: %s", esp_err_to_name(artworkError));
    }
    const esp_err_t indoorError = indoorService_.initialize(wifiManager_);
    if (indoorError != ESP_OK) {
        ESP_LOGE(TAG, "Indoor service initialization failed: %s", esp_err_to_name(indoorError));
    }

    ESP_LOGI(TAG, "ESP32Touch firmware started on ESP32-S3.");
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

        std::tm localTime = {};
        std::tm utcTime = {};
        char dateText[16] = {};
        const std::tm* displayedTime = nullptr;
        const std::tm* displayedUtc = nullptr;
        const char* statusText = "WIFI OFFLINE";

        if (timeInitializationFailed) {
            statusText = "TIME ERROR";
        } else if (timeService_.isInitialized()) {
            const esp_err_t timeError =
                timeService_.getLocalDateTime(localTime, utcTime, dateText, sizeof(dateText));
            if (timeError == ESP_OK) {
                displayedTime = &localTime;
                displayedUtc = &utcTime;
            } else if (timeError == ESP_ERR_INVALID_STATE) {
                statusText = "SYNCING NTP";
            } else {
                ESP_LOGE(TAG, "Could not read local time: %s",
                         esp_err_to_name(timeError));
                statusText = "CLOCK ERROR";
            }
        } else if (wifiManager_.isInitialized()) {
            statusText = wifiManager_.isConnected()
                             ? "STARTING NTP"
                             : "CONNECTING WIFI";
        }

        ESP_ERROR_CHECK(
            screenManager_.updateClock(display_, displayedTime, displayedUtc, statusText, dateText,
                                       weatherService_.snapshot(), indoorService_.snapshot()));
        vTaskDelay(CLOCK_UPDATE_INTERVAL);
    }
}
