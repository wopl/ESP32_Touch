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
#include "lvgl.h"
#define LODEPNG_NO_COMPILE_CPP
#include "src/libs/lodepng/lodepng.h"

namespace {
constexpr char TAG[] = "WEATHER_ART";
constexpr std::size_t MAX_PNG_SIZE = 512 * 1024;
constexpr std::size_t SCREEN_SIZE = 480;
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

bool validPngHeader(const uint8_t* data, std::size_t size)
{
    static constexpr uint8_t signature[] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    static constexpr uint8_t dimensions[] = {0, 0, 1, 0xe0, 0, 0, 1, 0xe0};
    return size >= 24 && std::memcmp(data, signature, sizeof(signature)) == 0 &&
           std::memcmp(data + 12, "IHDR", 4) == 0 &&
           std::memcmp(data + 16, dimensions, sizeof(dimensions)) == 0;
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

void WeatherArtwork::request(int scene)
{
    uint8_t* discarded = nullptr;
    portENTER_CRITICAL(&lock_);
    if (scene != requested_) {
        requested_ = scene;
        discarded = readyPixels_;
        readyPixels_ = nullptr;
        readyScene_ = -1;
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

uint8_t* WeatherArtwork::take(int scene)
{
    uint8_t* pixels = nullptr;
    portENTER_CRITICAL(&lock_);
    if (scene == requested_ && scene == readyScene_) {
        pixels = readyPixels_;
        readyPixels_ = nullptr;
        readyScene_ = -1;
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
    int lastScene = -1;
    int64_t nextFetch = 0;
    for (;;) {
        portENTER_CRITICAL(&lock_);
        const int scene = requested_;
        portEXIT_CRITICAL(&lock_);
        if (scene != lastScene) {
            lastScene = scene;
            nextFetch = 0;
        }
        const bool connected = wifi_->isConnected();
        if (!connected && nextFetch != INT64_MAX) {
            nextFetch = 0;
        }
        const int64_t now = esp_timer_get_time();
        if (scene >= 0 && connected &&
            std::time(nullptr) >= MINIMUM_VALID_TIME && now >= nextFetch) {
            portENTER_CRITICAL(&lock_);
            const bool startDownload = !paused_ && scene == requested_;
            if (startDownload) {
                downloading_ = true;
            }
            portEXIT_CRITICAL(&lock_);
            if (!startDownload) {
                vTaskDelay(pdMS_TO_TICKS(1000));
                continue;
            }
            uint8_t* pixels = nullptr;
            const esp_err_t error = download(scene, pixels);
            portENTER_CRITICAL(&lock_);
            downloading_ = false;
            portEXIT_CRITICAL(&lock_);
            if (error == ESP_OK) {
                portENTER_CRITICAL(&lock_);
                const bool stillRequested = scene == requested_;
                if (stillRequested) {
                    readyPixels_ = pixels;
                    readyScene_ = scene;
                }
                portEXIT_CRITICAL(&lock_);
                if (!stillRequested) {
                    std::free(pixels);
                } else {
                    ESP_LOGI(TAG, "Artwork scene %d downloaded", scene);
                }
                nextFetch = INT64_MAX;
            } else {
                ESP_LOGW(TAG, "Artwork download failed for scene %d: %s",
                         scene, esp_err_to_name(error));
                nextFetch = esp_timer_get_time() + RETRY_INTERVAL_US;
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
    const int written = std::snprintf(url, sizeof(url), "%.*s/download?path=%%2F&files=%s",
                                      static_cast<int>(shareLength), share, filename);
    if (written < 0 || static_cast<std::size_t>(written) >= sizeof(url)) {
        return ESP_ERR_INVALID_SIZE;
    }
    std::unique_ptr<uint8_t, decltype(&std::free)> png(
        static_cast<uint8_t*>(heap_caps_malloc(MAX_PNG_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)),
        &std::free);
    if (!png) {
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
                    while (used < MAX_PNG_SIZE) {
                        const int count = esp_http_client_read(
                            client, reinterpret_cast<char*>(png.get() + used), MAX_PNG_SIZE - used);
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
                    if (!complete) {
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
    if (!complete || !validPngHeader(png.get(), used)) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    unsigned width = 0;
    unsigned height = 0;
    lv_draw_buf_t* decoded = nullptr;
    const unsigned decodeError = lodepng_decode32(
        reinterpret_cast<unsigned char**>(&decoded), &width, &height, png.get(), used);
    if (decodeError != 0 || decoded == nullptr || width != SCREEN_SIZE || height != SCREEN_SIZE) {
        if (decoded != nullptr) {
            lv_draw_buf_destroy(decoded);
        }
        ESP_LOGW(TAG, "Artwork PNG decode failed: %u", decodeError);
        return ESP_ERR_INVALID_RESPONSE;
    }
    pixels = static_cast<uint8_t*>(heap_caps_malloc(
        SCREEN_SIZE * SCREEN_SIZE * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (pixels == nullptr) {
        lv_draw_buf_destroy(decoded);
        return ESP_ERR_NO_MEM;
    }
    for (std::size_t i = 0; i < SCREEN_SIZE * SCREEN_SIZE; ++i) {
        const uint8_t* rgba = decoded->data + i * 4;
        const uint16_t color = static_cast<uint16_t>((rgba[0] >> 3) << 11 |
                                                     (rgba[1] >> 2) << 5 |
                                                     (rgba[2] >> 3));
        pixels[i * 2] = static_cast<uint8_t>(color);
        pixels[i * 2 + 1] = static_cast<uint8_t>(color >> 8);
    }
    lv_draw_buf_destroy(decoded);
    return ESP_OK;
}
