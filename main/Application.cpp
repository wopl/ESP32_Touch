// #############################################################################
// ##                                                                         ##
// ## Application.cpp                          (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "Application.hpp"

#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
constexpr char TAG[] = "ESP32Touch";
constexpr TickType_t CLOCK_UPDATE_INTERVAL = pdMS_TO_TICKS(1000);
constexpr TickType_t MEMORY_DIAGNOSTICS_INTERVAL = pdMS_TO_TICKS(5000);

void logMemoryDiagnostics()
{
    constexpr uint32_t INTERNAL_HEAP_CAPS = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    constexpr uint32_t PSRAM_HEAP_CAPS = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;

    ESP_LOGI(TAG,
             "Memory: internal heap free/min=%u/%u B, PSRAM free/min=%u/%u B, "
             "app stack min-free=%u B",
             static_cast<unsigned>(heap_caps_get_free_size(INTERNAL_HEAP_CAPS)),
             static_cast<unsigned>(heap_caps_get_minimum_free_size(INTERNAL_HEAP_CAPS)),
             static_cast<unsigned>(heap_caps_get_free_size(PSRAM_HEAP_CAPS)),
             static_cast<unsigned>(heap_caps_get_minimum_free_size(PSRAM_HEAP_CAPS)),
             static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
}
}

void Application::run()
{
    esp_log_level_set(TAG, ESP_LOG_DEBUG);
    esp_log_level_set("WIFI_MANAGER", ESP_LOG_DEBUG);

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

    const esp_err_t ninaError = ninaWarningService_.initialize(wifiManager_);
    if (ninaError != ESP_OK) {
        ESP_LOGE(TAG, "NINA warning service initialization failed: %s",
                 esp_err_to_name(ninaError));
    }

    ESP_LOGI(TAG, "ESP32Touch firmware started on ESP32-S3.");
    ESP_LOGI(TAG, "Running on FreeRTOS with C++");

    logMemoryDiagnostics();
    TickType_t lastMemoryDiagnostics = xTaskGetTickCount();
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
        const std::tm* displayedTime = nullptr;
        const std::tm* displayedUtc = nullptr;
        const char* statusText = "WIFI OFFLINE";

        if (timeInitializationFailed) {
            statusText = "TIME ERROR";
        } else if (timeService_.isInitialized()) {
            const esp_err_t timeError = timeService_.getLocalDateTime(localTime, utcTime);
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

        const esp_err_t warningSnapshotError =
            ninaWarningService_.snapshot(ninaWarningText_, sizeof(ninaWarningText_));
        if (warningSnapshotError != ESP_OK) {
            ESP_LOGE(TAG, "Could not read NINA warning snapshot: %s",
                     esp_err_to_name(warningSnapshotError));
        }
        ESP_ERROR_CHECK(
            screenManager_.updateClock(displayedTime, displayedUtc, statusText,
                                       weatherService_.snapshot(), indoorService_.snapshot(),
                                       ninaWarningText_));
        const TickType_t now = xTaskGetTickCount();
        if ((now - lastMemoryDiagnostics) >= MEMORY_DIAGNOSTICS_INTERVAL) {
            logMemoryDiagnostics();
            ESP_LOGD(TAG, "Wi-Fi IP state=%s; clock time=%s",
                     wifiManager_.isConnected() ? "connected" : "waiting",
                     displayedTime != nullptr ? "available" : "waiting");
            lastMemoryDiagnostics = now;
        }
        vTaskDelay(CLOCK_UPDATE_INTERVAL);
    }
}
