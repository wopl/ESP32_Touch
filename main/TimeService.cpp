// #############################################################################
// ##                                                                         ##
// ## TimeService.cpp                           (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "TimeService.hpp"

#include <cstdlib>
#include <ctime>

#include "esp_log.h"
#include "esp_netif_sntp.h"

namespace {
constexpr char TAG[] = "TIME_SERVICE";
constexpr char BERLIN_TIMEZONE[] = "CET-1CEST,M3.5.0,M10.5.0/3";
constexpr char NTP_SERVER[] = "pool.ntp.org";
// Treat the ESP32's unset startup clock as unsynchronized.
constexpr time_t MINIMUM_VALID_TIME = 1704067200;
}

esp_err_t TimeService::initialize()
{
    if (initialized_) {
        return ESP_OK;
    }

    if (setenv("TZ", BERLIN_TIMEZONE, 1) != 0) {
        return ESP_FAIL;
    }
    tzset();

    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG(NTP_SERVER);
    config.sync_cb = timeSyncCallback;

    const esp_err_t error = esp_netif_sntp_init(&config);
    if (error != ESP_OK) {
        return error;
    }

    initialized_ = true;
    ESP_LOGI(TAG, "SNTP started using %s; timezone set to Europe/Berlin", NTP_SERVER);
    return ESP_OK;
}

esp_err_t TimeService::getLocalDateTime(char* timeBuffer, std::size_t timeBufferSize,
                                        char* dateBuffer,
                                        std::size_t dateBufferSize) const
{
    if (timeBuffer == nullptr || dateBuffer == nullptr ||
        timeBufferSize == 0 || dateBufferSize == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!initialized_) {
        return ESP_ERR_INVALID_STATE;
    }

    const time_t now = std::time(nullptr);
    if (now < MINIMUM_VALID_TIME) {
        return ESP_ERR_INVALID_STATE;
    }

    std::tm localTime = {};
    if (localtime_r(&now, &localTime) == nullptr) {
        return ESP_FAIL;
    }

    if (std::strftime(timeBuffer, timeBufferSize, "%H:%M:%S", &localTime) == 0 ||
        std::strftime(dateBuffer, dateBufferSize, "%A, %d %B %Y", &localTime) == 0) {
        return ESP_ERR_INVALID_SIZE;
    }

    return ESP_OK;
}

void TimeService::timeSyncCallback(struct timeval* timeValue)
{
    (void)timeValue;
    ESP_LOGI(TAG, "System time synchronized with NTP");
}
