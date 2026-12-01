// #############################################################################
// ##                                                                         ##
// ## WeatherService.cpp                       (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "WeatherService.hpp"

#include <ctime>
#include <memory>
#include <new>

#include "WifiManager.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/task.h"

namespace {
constexpr char TAG[] = "WEATHER";
constexpr char URL[] = "https://opendata.dwd.de/weather/weather_reports/poi/10513-BEOB.csv";
constexpr std::size_t BUFFER_SIZE = 8192;
constexpr int64_t REFRESH_INTERVAL_US = 5LL * 60 * 1000000;
constexpr int64_t RETRY_INTERVAL_US = 15LL * 1000000;
constexpr std::time_t MINIMUM_VALID_TIME = 1704067200;
}

esp_err_t WeatherService::initialize(const WifiManager& wifi)
{
    if (wifi_ != nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    wifi_ = &wifi;
    if (xTaskCreate(taskEntry, "weather", 8192, this, 4, nullptr) != pdPASS) {
        wifi_ = nullptr;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

WeatherData WeatherService::snapshot()
{
    portENTER_CRITICAL(&lock_);
    const WeatherData copy = data_;
    portEXIT_CRITICAL(&lock_);
    return copy;
}

void WeatherService::taskEntry(void* context)
{
    static_cast<WeatherService*>(context)->run();
}

void WeatherService::run()
{
    int64_t nextFetch = 0;
    for (;;) {
        const int64_t now = esp_timer_get_time();
        if (!wifi_->isConnected()) {
            nextFetch = 0;
        } else if (std::time(nullptr) >= MINIMUM_VALID_TIME && now >= nextFetch) {
            WeatherData observation;
            const esp_err_t error = fetch(observation);
            if (error == ESP_OK) {
                if (observation.invalidPresentWeather) {
                    ESP_LOGW(TAG, "Invalid DWD present weather code; using neutral artwork");
                }
                portENTER_CRITICAL(&lock_);
                data_ = observation;
                portEXIT_CRITICAL(&lock_);
                ESP_LOGI(TAG, "DWD observation updated");
                nextFetch = now + REFRESH_INTERVAL_US;
            } else {
                ESP_LOGW(TAG, "DWD observation update failed: %s", esp_err_to_name(error));
                nextFetch = now + RETRY_INTERVAL_US;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

esp_err_t WeatherService::fetch(WeatherData& result)
{
    std::unique_ptr<char[]> buffer(new (std::nothrow) char[BUFFER_SIZE]);
    if (!buffer) {
        return ESP_ERR_NO_MEM;
    }
    esp_http_client_config_t config = {};
    config.url = URL;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.timeout_ms = 10000;
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    esp_err_t error = esp_http_client_open(client, 0);
    if (error == ESP_OK) {
        if (esp_http_client_fetch_headers(client) < 0 ||
            esp_http_client_get_status_code(client) != 200) {
            error = ESP_FAIL;
        } else {
            std::size_t used = 0;
            int lines = 0;
            while (used < BUFFER_SIZE - 1 && lines < 4) {
                const int count = esp_http_client_read(client, buffer.get() + used,
                                                        BUFFER_SIZE - 1 - used);
                if (count <= 0) {
                    error = ESP_FAIL;
                    break;
                }
                for (int i = 0; i < count; ++i) {
                    if (buffer[used + i] == '\n') {
                        ++lines;
                    }
                }
                used += count;
            }
            buffer[used] = '\0';
            if (error == ESP_OK && (lines < 4 || !parseDwdObservation(buffer.get(), result))) {
                error = ESP_ERR_INVALID_RESPONSE;
            }
        }
        esp_http_client_close(client);
    }
    esp_http_client_cleanup(client);
    return error;
}
