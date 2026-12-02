#include "NinaWarningService.hpp"

#include <cstdio>
#include <ctime>
#include <cstring>
#include <memory>
#include <new>

#include "WifiManager.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/task.h"

namespace {
constexpr char TAG[] = "NINA";
constexpr char DASHBOARD_URLS[][96] = {
    "https://warnung.bund.de/api31/dashboard/053780000000.json",
    "https://warnung.bund.de/api31/dashboard/053820000000.json",
};
constexpr uint8_t REGION_LOCATIONS[] = {NINA_RBK_LOCATIONS, NINA_LOCATION_LOHMAR};
constexpr std::size_t HTTP_BUFFER_SIZE = 32768;
constexpr int64_t REFRESH_INTERVAL_US = 60LL * 1000000;
constexpr int64_t RETRY_INTERVAL_US = 15LL * 1000000;
constexpr bool TEST_WARNING_SIMULATION_ENABLED = true;
constexpr int64_t TEST_WARNING_DELAY_US = 60LL * 1000000;
constexpr int64_t TEST_WARNING_DURATION_US = 180LL * 1000000;
constexpr char TEST_WARNING_TEXT[] =
    "TESTWARNUNG: SCHWERE WETTERWARNUNG für Lohmar - schweres Gewitter, Starkregen, "
    "Hagel und schwere Sturmböen";
constexpr std::time_t MINIMUM_VALID_TIME = 1704067200;

esp_err_t fetchJson(const char* url, char* buffer, std::size_t capacity)
{
    esp_http_client_config_t config = {};
    config.url = url;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.timeout_ms = 15000;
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
            while (used < capacity - 1) {
                const int count = esp_http_client_read(client, buffer + used,
                                                       capacity - 1 - used);
                if (count < 0) {
                    error = ESP_FAIL;
                    break;
                }
                if (count == 0) {
                    break;
                }
                used += static_cast<std::size_t>(count);
            }
            if (error == ESP_OK && used == capacity - 1) {
                error = ESP_ERR_INVALID_SIZE;
            }
            buffer[used] = '\0';
            if (error == ESP_OK && used == 0) {
                error = ESP_ERR_INVALID_RESPONSE;
            }
        }
        esp_http_client_close(client);
    }
    esp_http_client_cleanup(client);
    return error;
}

bool sameSummary(const NinaWarningItem& cached, const NinaWarningSummary& summary)
{
    return cached.version == summary.version &&
           std::strcmp(cached.id, summary.id) == 0 &&
           std::strcmp(cached.title, summary.title) == 0;
}

const NinaWarningItem* findCached(const NinaWarningRegionSnapshot& snapshot,
                                  const NinaWarningSummary& summary)
{
    for (std::size_t index = 0; index < snapshot.count; ++index) {
        if (sameSummary(snapshot.items[index], summary)) {
            return &snapshot.items[index];
        }
    }
    return nullptr;
}

bool validWarningId(const char* id)
{
    if (id == nullptr || id[0] == '\0' ||
        std::strcmp(id, ".") == 0 || std::strcmp(id, "..") == 0) {
        return false;
    }
    for (const char* character = id; *character != '\0'; ++character) {
        const char value = *character;
        if (!((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
              (value >= '0' && value <= '9') || value == '-' || value == '_' ||
              value == '.')) {
            return false;
        }
    }
    return true;
}
}

esp_err_t NinaWarningService::initialize(const WifiManager& wifi)
{
    if (wifi_ != nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    wifi_ = &wifi;
    if (xTaskCreate(taskEntry, "nina", 8192, this, 4, nullptr) != pdPASS) {
        wifi_ = nullptr;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

esp_err_t NinaWarningService::snapshot(char* output, std::size_t capacity)
{
    if (output == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    if (capacity < sizeof(warningText_)) {
        return ESP_ERR_INVALID_SIZE;
    }
    portENTER_CRITICAL(&lock_);
    std::memcpy(output, warningText_, sizeof(warningText_));
    portEXIT_CRITICAL(&lock_);
    return ESP_OK;
}

void NinaWarningService::taskEntry(void* context)
{
    static_cast<NinaWarningService*>(context)->run();
}

void NinaWarningService::publish(const char* text)
{
    const std::size_t length = std::strlen(text);
    if (length >= sizeof(warningText_)) {
        ESP_LOGE(TAG, "NINA ticker text exceeds its buffer");
        return;
    }

    portENTER_CRITICAL(&lock_);
    std::memset(warningText_, 0, sizeof(warningText_));
    std::memcpy(warningText_, text, length);
    portEXIT_CRITICAL(&lock_);
}

void NinaWarningService::run()
{
    int64_t nextFetch = 0;
    int64_t testWarningStartedAt = 0;
    bool testWarningStarted = false;
    bool testWarningCleared = false;
    for (;;) {
        const int64_t now = esp_timer_get_time();
        if (TEST_WARNING_SIMULATION_ENABLED && !testWarningStarted &&
            now >= TEST_WARNING_DELAY_US) {
            testWarningStartedAt = now;
            testWarningStarted = true;
            publish(TEST_WARNING_TEXT);
            ESP_LOGI(TAG, "Test warning started for Lohmar");
        }
        const bool testWarningActive =
            testWarningStarted && now - testWarningStartedAt < TEST_WARNING_DURATION_US;
        if (testWarningStarted && !testWarningActive && !testWarningCleared) {
            if (buildNinaWarningText(regions_[0], regions_[1], candidateText_,
                                     sizeof(candidateText_))) {
                publish(candidateText_);
                testWarningCleared = true;
                ESP_LOGI(TAG, "Test warning cleared");
            } else {
                ESP_LOGE(TAG, "Could not restore the NINA ticker after the test warning");
            }
        }

        if (!wifi_->isConnected()) {
            nextFetch = 0;
        } else if (std::time(nullptr) >= MINIMUM_VALID_TIME && now >= nextFetch) {
            bool updated = false;
            bool allUpdated = true;
            for (std::size_t index = 0; index < 2; ++index) {
                const esp_err_t error = fetchRegion(index, candidateRegion_);
                if (error == ESP_OK) {
                    regions_[index] = candidateRegion_;
                    updated = true;
                    ESP_LOGI(TAG, "NINA region %u updated with %u alerts",
                             static_cast<unsigned>(index),
                             static_cast<unsigned>(candidateRegion_.count));
                } else {
                    allUpdated = false;
                    ESP_LOGW(TAG, "NINA region %u update failed: %s",
                             static_cast<unsigned>(index), esp_err_to_name(error));
                }
            }

            if (updated && !testWarningActive) {
                if (buildNinaWarningText(regions_[0], regions_[1], candidateText_,
                                         sizeof(candidateText_))) {
                    publish(candidateText_);
                } else {
                    ESP_LOGE(TAG, "Could not assemble the NINA warning ticker text");
                }
            }
            nextFetch = now + (allUpdated ? REFRESH_INTERVAL_US : RETRY_INTERVAL_US);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

esp_err_t NinaWarningService::fetchRegion(std::size_t regionIndex,
                                          NinaWarningRegionSnapshot& result)
{
    if (regionIndex >= 2) {
        return ESP_ERR_INVALID_ARG;
    }

    std::unique_ptr<NinaWarningSummary[]> summaries(
        new (std::nothrow) NinaWarningSummary[NINA_WARNING_MAX_PER_REGION]);
    std::unique_ptr<char[]> dashboard(new (std::nothrow) char[HTTP_BUFFER_SIZE]);
    if (!summaries || !dashboard) {
        return ESP_ERR_NO_MEM;
    }

    std::size_t summaryCount = 0;
    esp_err_t error = fetchJson(DASHBOARD_URLS[regionIndex], dashboard.get(),
                                HTTP_BUFFER_SIZE);
    if (error != ESP_OK) {
        return error;
    }
    if (!parseNinaDashboard(dashboard.get(), summaries.get(),
                            NINA_WARNING_MAX_PER_REGION, summaryCount)) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    result = {};
    for (std::size_t index = 0; index < summaryCount; ++index) {
        const NinaWarningSummary& summary = summaries[index];
        if (!summary.valid || std::strcmp(summary.messageType, "Cancel") == 0) {
            continue;
        }

        const NinaWarningItem* cached = findCached(regions_[regionIndex], summary);
        if (cached != nullptr) {
            result.items[result.count++] = *cached;
            continue;
        }

        NinaWarningDetails details;
        error = fetchDetails(summary.id, details);
        if (error != ESP_OK) {
            return error;
        }
        NinaWarningItem& item = result.items[result.count++];
        std::strcpy(item.id, summary.id);
        std::strcpy(item.title, summary.title);
        item.version = summary.version;
        if (details.active) {
            item.locations = ninaWarningLocationMask(details.areaDescription, summary.title,
                                                      REGION_LOCATIONS[regionIndex]);
        }
    }
    return ESP_OK;
}

esp_err_t NinaWarningService::fetchDetails(const char* id, NinaWarningDetails& details)
{
    if (!validWarningId(id)) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    char url[192] = {};
    const int length = std::snprintf(url, sizeof(url),
                                     "https://warnung.bund.de/api31/warnings/%s.json", id);
    if (length < 0 || static_cast<std::size_t>(length) >= sizeof(url)) {
        return ESP_ERR_INVALID_SIZE;
    }
    std::unique_ptr<char[]> buffer(new (std::nothrow) char[HTTP_BUFFER_SIZE]);
    if (!buffer) {
        return ESP_ERR_NO_MEM;
    }
    const esp_err_t error = fetchJson(url, buffer.get(), HTTP_BUFFER_SIZE);
    if (error != ESP_OK) {
        return error;
    }
    return parseNinaWarningDetails(buffer.get(), details)
               ? ESP_OK
               : ESP_ERR_INVALID_RESPONSE;
}
