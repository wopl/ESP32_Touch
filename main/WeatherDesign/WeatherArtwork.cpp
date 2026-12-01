// #############################################################################
// ##                                                                         ##
// ## WeatherArtwork.cpp                       (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "WeatherArtwork.hpp"
#include "WeatherScene.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <strings.h>

#include "WifiManager.hpp"
#include "secret.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/task.h"

namespace {
constexpr char TAG[] = "WEATHER_ART";
constexpr std::size_t IMAGE_BYTES = 480 * 480 * 2;
constexpr int64_t RETRY_INTERVAL_US = 15LL * 1000000;
constexpr std::time_t MINIMUM_VALID_TIME = 1704067200;
struct ResponseHeaders {
    char location[1024] = {};
};

esp_err_t onHttpEvent(esp_http_client_event_t* event)
{
    if (event->event_id == HTTP_EVENT_ON_HEADER &&
        strcasecmp(event->header_key, "Location") == 0) {
        auto* headers = static_cast<ResponseHeaders*>(event->user_data);
        const int length = std::snprintf(headers->location, sizeof(headers->location),
                                         "%s", event->header_value);
        if (length < 0 || static_cast<std::size_t>(length) >= sizeof(headers->location)) {
            return ESP_ERR_INVALID_SIZE;
        }
    }
    return ESP_OK;
}

}

esp_err_t WeatherArtwork::initialize(const WifiManager& wifi)
{
    if (wifi_ != nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    wifi_ = &wifi;
    if (xTaskCreate(taskEntry, "weather_art", 8192, this, 3, nullptr) != pdPASS) {
        wifi_ = nullptr;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

void WeatherArtwork::request(unsigned design, int scene)
{
    if (design >= WEATHER_DESIGN_COUNT) {
        ESP_LOGE(TAG, "Invalid weather design %u", design);
        return;
    }
    uint8_t* discarded = nullptr;
    portENTER_CRITICAL(&lock_);
    if (scene != requested_[design]) {
        requested_[design] = scene;
        ++generation_[design];
        discarded = readyPixels_[design];
        readyPixels_[design] = nullptr;
        readyScene_[design] = -1;
    }
    portEXIT_CRITICAL(&lock_);
    std::free(discarded);
}

void WeatherArtwork::setPaused(bool paused)
{
    portENTER_CRITICAL(&lock_);
    paused_ = paused;
    portEXIT_CRITICAL(&lock_);
}

bool WeatherArtwork::pausedAndIdle()
{
    portENTER_CRITICAL(&lock_);
    const bool idle = paused_ && !downloading_;
    portEXIT_CRITICAL(&lock_);
    return idle;
}

uint8_t* WeatherArtwork::take(unsigned design, int scene)
{
    if (design >= WEATHER_DESIGN_COUNT) {
        ESP_LOGE(TAG, "Invalid weather design %u", design);
        return nullptr;
    }
    uint8_t* pixels = nullptr;
    portENTER_CRITICAL(&lock_);
    if (scene == requested_[design] && scene == readyScene_[design]) {
        pixels = readyPixels_[design];
        readyPixels_[design] = nullptr;
        readyScene_[design] = -1;
    }
    portEXIT_CRITICAL(&lock_);
    return pixels;
}

void WeatherArtwork::taskEntry(void* context)
{
    static_cast<WeatherArtwork*>(context)->run();
}

void WeatherArtwork::run()
{
    uint32_t lastGeneration[WEATHER_DESIGN_COUNT] = {};
    int64_t nextFetch[WEATHER_DESIGN_COUNT] = {};
    for (;;) {
        const bool connected = wifi_->isConnected();
        for (unsigned design = 0; design < WEATHER_DESIGN_COUNT; ++design) {
            const bool validTime = std::time(nullptr) >= MINIMUM_VALID_TIME;
            const int64_t now = esp_timer_get_time();
            portENTER_CRITICAL(&lock_);
            const int scene = requested_[design];
            const uint32_t generation = generation_[design];
            if (generation != lastGeneration[design]) {
                lastGeneration[design] = generation;
                nextFetch[design] = 0;
            }
            if (!connected && nextFetch[design] != INT64_MAX) {
                nextFetch[design] = 0;
            }
            const bool startDownload = !paused_ && scene >= 0 && connected &&
                                       validTime && now >= nextFetch[design];
            if (startDownload) {
                downloading_ = true;
            }
            portEXIT_CRITICAL(&lock_);
            if (!startDownload) {
                continue;
            }
            uint8_t* pixels = nullptr;
            const esp_err_t error = download(scene, pixels);
            portENTER_CRITICAL(&lock_);
            downloading_ = false;
            const bool stillRequested = generation == generation_[design];
            if (error == ESP_OK && stillRequested) {
                readyPixels_[design] = pixels;
                readyScene_[design] = scene;
            }
            portEXIT_CRITICAL(&lock_);
            if (error == ESP_OK) {
                if (!stillRequested) {
                    std::free(pixels);
                } else {
                    ESP_LOGI(TAG, "Artwork scene %d downloaded", scene);
                }
                nextFetch[design] = stillRequested ? INT64_MAX : 0;
            } else {
                ESP_LOGW(TAG, "Artwork download failed for scene %d: %s",
                         scene, esp_err_to_name(error));
                nextFetch[design] = stillRequested ? esp_timer_get_time() + RETRY_INTERVAL_US : 0;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

esp_err_t WeatherArtwork::download(int scene, uint8_t*& pixels)
{
    char filename[80] = {};
    if (!weatherSceneFilename(scene, filename, sizeof(filename))) {
        return ESP_ERR_INVALID_ARG;
    }
    const char* share = WEATHER_ARTWORK_URL;
    if (std::strncmp(share, "https://", 8) != 0 ||
        std::strpbrk(share, "?#@") != nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    const char* path = std::strchr(share + 8, '/');
    if (path == nullptr || path == share + 8) {
        return ESP_ERR_INVALID_ARG;
    }
    const std::size_t originLength = static_cast<std::size_t>(path - share);
    std::size_t shareLength = std::strlen(share);
    while (shareLength > originLength && share[shareLength - 1] == '/') {
        --shareLength;
    }
    char url[1024] = {};
    const int written = std::snprintf(url, sizeof(url), "%.*s/download?path=%%2FRaw&files=%s",
                                      static_cast<int>(shareLength), share, filename);
    if (written < 0 || static_cast<std::size_t>(written) >= sizeof(url)) {
        return ESP_ERR_INVALID_SIZE;
    }
    std::unique_ptr<uint8_t, decltype(&std::free)> raw(
        static_cast<uint8_t*>(heap_caps_malloc(IMAGE_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)),
        &std::free);
    if (!raw) {
        return ESP_ERR_NO_MEM;
    }

    std::size_t used = 0;
    bool complete = false;
    for (int redirects = 0; redirects < 4; ++redirects) {
        ResponseHeaders headers;
        esp_http_client_config_t config = {};
        config.url = url;
        config.crt_bundle_attach = esp_crt_bundle_attach;
        config.timeout_ms = 10000;
        config.disable_auto_redirect = true;
        config.event_handler = onHttpEvent;
        config.user_data = &headers;
        esp_http_client_handle_t client = esp_http_client_init(&config);
        if (client == nullptr) {
            return ESP_ERR_NO_MEM;
        }
        esp_err_t error = esp_http_client_open(client, 0);
        int status = 0;
        if (error == ESP_OK) {
            if (esp_http_client_fetch_headers(client) < 0) {
                error = ESP_FAIL;
            } else {
                status = esp_http_client_get_status_code(client);
                if (status == 200) {
                    const int64_t contentLength = esp_http_client_get_content_length(client);
                    if (contentLength > 0 && contentLength != static_cast<int64_t>(IMAGE_BYTES)) {
                        error = ESP_ERR_INVALID_SIZE;
                    }
                    while (error == ESP_OK && used < IMAGE_BYTES) {
                        const int count = esp_http_client_read(
                            client, reinterpret_cast<char*>(raw.get() + used), IMAGE_BYTES - used);
                        if (count < 0) {
                            error = ESP_FAIL;
                            break;
                        }
                        if (count == 0) {
                            break;
                        }
                        used += static_cast<std::size_t>(count);
                    }
                    complete = esp_http_client_is_complete_data_received(client);
                    if (error == ESP_OK && used == IMAGE_BYTES && !complete) {
                        char extra;
                        const int count = esp_http_client_read(client, &extra, 1);
                        if (count != 0) {
                            error = ESP_ERR_INVALID_SIZE;
                        }
                        complete = esp_http_client_is_complete_data_received(client);
                    }
                    if (error == ESP_OK && (!complete || used != IMAGE_BYTES)) {
                        ESP_LOGW(TAG, "Incomplete artwork body: %u bytes (expected %lld)",
                                 static_cast<unsigned>(used), static_cast<long long>(contentLength));
                        error = ESP_ERR_INVALID_SIZE;
                    }
                }
            }
            esp_http_client_close(client);
        }
        esp_http_client_cleanup(client);
        if (error != ESP_OK) {
            return error;
        }
        if (status == 200) {
            break;
        }
        if (status != 301 && status != 302 && status != 303 && status != 307 && status != 308) {
            ESP_LOGW(TAG, "Artwork server returned HTTP %d", status);
            return ESP_ERR_INVALID_RESPONSE;
        }
        if (std::strncmp(headers.location, share, originLength) != 0 ||
            headers.location[originLength] != '/') {
            return ESP_ERR_INVALID_RESPONSE;
        }
        std::memcpy(url, headers.location, std::strlen(headers.location) + 1);
    }
    if (!complete || used != IMAGE_BYTES) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    pixels = raw.release();
    return ESP_OK;
}
