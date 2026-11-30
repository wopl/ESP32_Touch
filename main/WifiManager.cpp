// #############################################################################
// ##                                                                         ##
// ## WifiManager.cpp                           (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "WifiManager.hpp"

#include <cstring>

#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

#include "secret.h"

namespace {
constexpr char TAG[] = "WIFI_MANAGER";
}

esp_err_t WifiManager::initialize()
{
    if (initialized_) {
        return ESP_OK;
    }

    wifi_config_t wifiConfig = {};
    const std::size_t ssidLength = std::strlen(WIFI_SSID);
    const std::size_t passwordLength = std::strlen(WIFI_PASSWORD);
    if (ssidLength == 0 || ssidLength > sizeof(wifiConfig.sta.ssid) ||
        passwordLength >= sizeof(wifiConfig.sta.password)) {
        ESP_LOGE(TAG, "Configure valid Wi-Fi credentials in main/secret.h");
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t nvsError = nvs_flash_init();
    if (nvsError != ESP_OK) {
        return nvsError;
    }

    esp_err_t error = esp_netif_init();
    if (error != ESP_OK && error != ESP_ERR_INVALID_STATE) {
        return error;
    }

    error = esp_event_loop_create_default();
    if (error != ESP_OK && error != ESP_ERR_INVALID_STATE) {
        return error;
    }

    if (esp_netif_create_default_wifi_sta() == nullptr) {
        return ESP_FAIL;
    }

    wifi_init_config_t wifiInitConfig = WIFI_INIT_CONFIG_DEFAULT();
    error = esp_wifi_init(&wifiInitConfig);
    if (error != ESP_OK) {
        return error;
    }

    esp_event_handler_instance_t wifiEventHandler = nullptr;
    error = esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, eventHandler, this, &wifiEventHandler);
    if (error != ESP_OK) {
        return error;
    }

    esp_event_handler_instance_t ipEventHandler = nullptr;
    error = esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, eventHandler, this, &ipEventHandler);
    if (error != ESP_OK) {
        return error;
    }

    std::memcpy(wifiConfig.sta.ssid, WIFI_SSID, ssidLength);
    std::memcpy(wifiConfig.sta.password, WIFI_PASSWORD, passwordLength);
    wifiConfig.sta.threshold.authmode = WIFI_AUTH_OPEN;

    error = esp_wifi_set_mode(WIFI_MODE_STA);
    if (error != ESP_OK) {
        return error;
    }

    error = esp_wifi_set_config(WIFI_IF_STA, &wifiConfig);
    if (error != ESP_OK) {
        return error;
    }

    error = esp_wifi_start();
    if (error != ESP_OK) {
        return error;
    }

    initialized_ = true;
    ESP_LOGI(TAG, "Wi-Fi station started");
    return ESP_OK;
}

void WifiManager::eventHandler(void* argument, esp_event_base_t eventBase,
                               int32_t eventId, void* eventData)
{
    (void)eventData;
    auto* manager = static_cast<WifiManager*>(argument);
    if (manager != nullptr) {
        manager->handleEvent(eventBase, eventId);
    }
}

void WifiManager::handleEvent(esp_event_base_t eventBase, int32_t eventId)
{
    if (eventBase == WIFI_EVENT && eventId == WIFI_EVENT_STA_START) {
        const esp_err_t error = esp_wifi_connect();
        if (error != ESP_OK) {
            logConnectionError(error);
        }
    } else if (eventBase == WIFI_EVENT && eventId == WIFI_EVENT_STA_DISCONNECTED) {
        connected_.store(false);
        ESP_LOGW(TAG, "Wi-Fi disconnected; retrying connection");
        const esp_err_t error = esp_wifi_connect();
        if (error != ESP_OK) {
            logConnectionError(error);
        }
    } else if (eventBase == IP_EVENT && eventId == IP_EVENT_STA_GOT_IP) {
        connected_.store(true);
        ESP_LOGI(TAG, "Wi-Fi connected and IP address acquired");
    }
}

void WifiManager::logConnectionError(esp_err_t error) const
{
    ESP_LOGE(TAG, "Wi-Fi connection request failed: %s", esp_err_to_name(error));
}
