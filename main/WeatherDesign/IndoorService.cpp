// #############################################################################
// ##                                                                         ##
// ## IndoorService.cpp                        (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "IndoorService.hpp"

#include <cstring>
#include <memory>
#include <new>

#include "WifiManager.hpp"
#include "secret.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/task.h"

namespace {
constexpr char TAG[] = "INDOOR";
constexpr std::size_t MAX_RESPONSE = 8192;
constexpr int64_t REFRESH_INTERVAL_US = 60LL * 1000000;
constexpr int64_t RETRY_INTERVAL_US = 15LL * 1000000;
constexpr const char* URLS[IndoorData::ROOM_COUNT] = {
    FHEM_SLEEP_URL, FHEM_OFFICE_URL, FHEM_LIVING_URL
};
constexpr const char* ROOMS[IndoorData::ROOM_COUNT] = {"sleep", "office", "living"};
}

esp_err_t IndoorService::initialize(const WifiManager& wifi)
{
    if (wifi_ != nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    wifi_ = &wifi;
    if (xTaskCreate(taskEntry, "indoor", 8192, this, 3, nullptr) != pdPASS) {
        wifi_ = nullptr;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

IndoorData IndoorService::snapshot()
{
    portENTER_CRITICAL(&lock_);
    const IndoorData copy = data_;
    portEXIT_CRITICAL(&lock_);
    return copy;
}

void IndoorService::taskEntry(void* context)
{
    static_cast<IndoorService*>(context)->run();
}

void IndoorService::run()
{
    int64_t nextFetch = 0;
    for (;;) {
        if (!wifi_->isConnected()) {
            portENTER_CRITICAL(&lock_);
            data_ = {};
            portEXIT_CRITICAL(&lock_);
            nextFetch = 0;
        } else if (esp_timer_get_time() >= nextFetch) {
            IndoorTemperature values[IndoorData::ROOM_COUNT] = {};
            esp_err_t errors[IndoorData::ROOM_COUNT] = {};
            bool failed = false;
            for (std::size_t i = 0; i < IndoorData::ROOM_COUNT; ++i) {
                if (URLS[i][0] == '\0') {
                    portENTER_CRITICAL(&lock_);
                    data_.rooms[i] = {};
                    portEXIT_CRITICAL(&lock_);
                    continue;
                }
                std::size_t previous = 0;
                while (previous < i && std::strcmp(URLS[previous], URLS[i]) != 0) {
                    ++previous;
                }
                if (previous < i) {
                    values[i] = values[previous];
                    errors[i] = errors[previous];
                } else {
                    errors[i] = fetch(URLS[i], values[i]);
                }
                if (errors[i] != ESP_OK) {
                    ESP_LOGW(TAG, "Could not update %s temperature: %s",
                             ROOMS[i], esp_err_to_name(errors[i]));
                    failed = true;
                }
                portENTER_CRITICAL(&lock_);
                data_.rooms[i] = values[i];
                portEXIT_CRITICAL(&lock_);
            }
            nextFetch = esp_timer_get_time() +
                        (failed ? RETRY_INTERVAL_US : REFRESH_INTERVAL_US);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

esp_err_t IndoorService::fetch(const char* url, IndoorTemperature& temperature)
{
    if (url == nullptr || (std::strncmp(url, "http://", 7) != 0 &&
                           std::strncmp(url, "https://", 8) != 0)) {
        return ESP_ERR_INVALID_ARG;
    }
    std::unique_ptr<char[]> buffer(new (std::nothrow) char[MAX_RESPONSE + 1]);
    if (!buffer) {
        return ESP_ERR_NO_MEM;
    }
    esp_http_client_config_t config = {};
    config.url = url;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.timeout_ms = 10000;
    config.disable_auto_redirect = true;
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    esp_err_t error = esp_http_client_open(client, 0);
    if (error == ESP_OK) {
        if (esp_http_client_fetch_headers(client) < 0 ||
            esp_http_client_get_status_code(client) != 200) {
            error = ESP_ERR_INVALID_RESPONSE;
        } else {
            std::size_t used = 0;
            while (used < MAX_RESPONSE) {
                const int count = esp_http_client_read(client, buffer.get() + used,
                                                        MAX_RESPONSE - used);
                if (count < 0) {
                    error = ESP_FAIL;
                    break;
                }
                if (count == 0) {
                    break;
                }
                used += static_cast<std::size_t>(count);
            }
            buffer[used] = '\0';
            if (error == ESP_OK &&
                (!esp_http_client_is_complete_data_received(client) ||
                 !parseFhemTemperature(buffer.get(), temperature))) {
                error = ESP_ERR_INVALID_RESPONSE;
            }
        }
        esp_http_client_close(client);
    }
    esp_http_client_cleanup(client);
    return error;
}
