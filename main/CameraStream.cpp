// #############################################################################
// ##                                                                         ##
// ## CameraStream.cpp                          (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "CameraStream.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

#include "WifiManager.hpp"
#include "WeatherDesign/WeatherArtwork.hpp"
#include "secret.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/task.h"
#include "jpeg_decoder.h"

namespace {
constexpr char TAG[] = "CAMERA";
constexpr int32_t MAX_SIZE = 512;
constexpr std::size_t MAX_JPEG_SIZE = 512 * 1024;
constexpr std::size_t MAX_PART_HEADER = 1024;
constexpr std::size_t BUFFER_SIZE = MAX_JPEG_SIZE + MAX_PART_HEADER;
constexpr std::size_t FRAME_BYTES = static_cast<std::size_t>(MAX_SIZE) * MAX_SIZE * 2;
constexpr TickType_t RETRY_DELAY = pdMS_TO_TICKS(1000);
constexpr TickType_t IDLE_DELAY = pdMS_TO_TICKS(200);
constexpr int FAILURES_BEFORE_ERROR = 3;
constexpr int RELEASE_DELAY_TICKS = 5;
constexpr char CONTENT_LENGTH[] = "content-length:";

struct Source {
    const char* name;
    const char* host;
    const char* user;
    const char* password;
};

Source sourceFor(int camera)
{
    if (camera == 0) {
        return {"Q24", MOBOTIX_Q24_HOST, MOBOTIX_Q24_USER, MOBOTIX_Q24_PASSWORD};
    }
    return {"T24", MOBOTIX_T24_HOST, MOBOTIX_T24_USER, MOBOTIX_T24_PASSWORD};
}
}

void CameraStream::selectNextCamera()
{
    portENTER_CRITICAL(&lock_);
    camera_ = 1 - camera_.load();
    ++generation_;
    ready_ = -1;
    state_ = State::CONNECTING;
    portEXIT_CRITICAL(&lock_);
}

const char* CameraStream::cameraName() const
{
    return sourceFor(camera_.load()).name;
}

esp_err_t CameraStream::initialize(const WifiManager& wifi, WeatherArtwork& artwork)
{
    if (wifi_ != nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    wifi_ = &wifi;
    artwork_ = &artwork;
    if (xTaskCreate(taskEntry, "camera", 8192, this, 2, nullptr) != pdPASS) {
        wifi_ = nullptr;
        artwork_ = nullptr;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

void CameraStream::setActive(bool active)
{
    portENTER_CRITICAL(&lock_);
    ++generation_;
    if (active) {
        artwork_->setPaused(true);
        ready_ = -1;
        state_ = State::CONNECTING;
    } else {
        ready_ = -1;
        state_ = State::IDLE;
    }
    active_ = active;
    portEXIT_CRITICAL(&lock_);
}

const lv_image_dsc_t* CameraStream::takeFrame()
{
    const lv_image_dsc_t* frame = nullptr;
    portENTER_CRITICAL(&lock_);
    if (active_ && ready_ >= 0) {
        front_ = ready_;
        ready_ = -1;
        frame = &frames_[front_];
    }
    portEXIT_CRITICAL(&lock_);
    return frame;
}

void CameraStream::taskEntry(void* context)
{
    static_cast<CameraStream*>(context)->run();
}

esp_err_t CameraStream::decodeInto(int buffer, const uint8_t* jpeg, std::size_t jpegSize)
{
    esp_jpeg_image_cfg_t config = {};
    config.indata = const_cast<uint8_t*>(jpeg);
    config.indata_size = static_cast<uint32_t>(jpegSize);
    config.outbuf = pixels_[buffer];
    config.outbuf_size = FRAME_BYTES;
    config.out_format = JPEG_IMAGE_FORMAT_RGB565;
    config.out_scale = JPEG_IMAGE_SCALE_0;

    esp_jpeg_image_output_t info = {};
    esp_err_t error = esp_jpeg_get_image_info(&config, &info);
    if (error != ESP_OK) {
        return error;
    }
    int scale = 0;
    while (scale < 3 && ((info.width >> scale) > MAX_SIZE || (info.height >> scale) > MAX_SIZE)) {
        ++scale;
    }
    config.out_scale = static_cast<esp_jpeg_image_scale_t>(scale);

    esp_jpeg_image_output_t output = {};
    error = esp_jpeg_decode(&config, &output);
    if (error != ESP_OK) {
        return error;
    }

    lv_image_dsc_t& frame = frames_[buffer];
    frame = {};
    frame.header.magic = LV_IMAGE_HEADER_MAGIC;
    frame.header.cf = LV_COLOR_FORMAT_RGB565;
    frame.header.w = output.width;
    frame.header.h = output.height;
    frame.header.stride = static_cast<uint32_t>(output.width) * 2;
    frame.data_size = static_cast<uint32_t>(output.width) * output.height * 2;
    frame.data = pixels_[buffer];
    return ESP_OK;
}

// Polls single JPEGs from the camera; the image profile in the URL defines size and view.
esp_err_t CameraStream::streamFrames(uint8_t* buffer, int& failures, uint32_t generation)
{
    const int selected = camera_.load();
    const Source source = sourceFor(selected);
    char url[192] = {};
    int urlLength;
    if (std::strncmp(source.host, "http", 4) == 0) {
        urlLength = std::snprintf(url, sizeof(url), "%s", source.host);
    } else {
        urlLength = std::snprintf(url, sizeof(url), "http://%s/cgi-bin/image.jpg?imgprof=ESP32Touch",
                                  source.host);
    }
    if (urlLength < 0 || static_cast<std::size_t>(urlLength) >= sizeof(url)) {
        ESP_LOGE(TAG, "Camera URL is too long");
        return ESP_ERR_INVALID_SIZE;
    }
    uint32_t frameCount = 0;
    while (active_ && generation_ == generation) {
        esp_http_client_config_t config = {};
        config.url = url;
        config.username = source.user;
        config.password = source.password;
        config.auth_type = HTTP_AUTH_TYPE_BASIC;
        config.crt_bundle_attach = esp_crt_bundle_attach;
        config.timeout_ms = 8000;
        config.buffer_size = 2048;
        esp_http_client_handle_t client = esp_http_client_init(&config);
        if (client == nullptr) {
            return ESP_ERR_NO_MEM;
        }

        esp_err_t error = esp_http_client_open(client, 0);
        std::size_t have = 0;
        if (error == ESP_OK) {
            esp_http_client_fetch_headers(client);
            const int status = esp_http_client_get_status_code(client);
            if (status != 200) {
                ESP_LOGW(TAG, "Camera returned HTTP %d", status);
                error = ESP_ERR_INVALID_RESPONSE;
            }
        }
        while (error == ESP_OK && have < MAX_JPEG_SIZE) {
            const int count = esp_http_client_read(
                client, reinterpret_cast<char*>(buffer + have),
                static_cast<int>(MAX_JPEG_SIZE - have));
            if (count < 0) {
                error = ESP_FAIL;
            } else if (count == 0) {
                break;
            } else {
                have += static_cast<std::size_t>(count);
            }
        }
        if (error == ESP_OK && have == MAX_JPEG_SIZE &&
            !esp_http_client_is_complete_data_received(client)) {
            error = ESP_ERR_INVALID_SIZE;
        }
        esp_http_client_close(client);
        esp_http_client_cleanup(client);
        if (!active_ || generation_ != generation) {
            return ESP_OK;
        }
        if (error == ESP_OK && have == 0) {
            error = ESP_ERR_INVALID_RESPONSE;
        }
        if (error == ESP_OK) {
            portENTER_CRITICAL(&lock_);
            const int target = 1 - front_;
            ready_ = -1;
            portEXIT_CRITICAL(&lock_);
            error = decodeInto(target, buffer, have);
            if (error == ESP_OK) {
                portENTER_CRITICAL(&lock_);
                const bool current = active_ && generation_ == generation;
                if (current) {
                    ready_ = target;
                    state_ = State::STREAMING;
                }
                portEXIT_CRITICAL(&lock_);
                if (current) {
                    failures = 0;
                }
                if (current && ++frameCount % 20 == 1) {
                    ESP_LOGI(TAG, "Frame %u: %u bytes", static_cast<unsigned>(frameCount),
                             static_cast<unsigned>(have));
                }
            }
        }
        if (error != ESP_OK) {
            return error;
        }
    }
    return ESP_OK;
}
bool CameraStream::allocateBuffers(uint8_t*& buffer)
{
    buffer = static_cast<uint8_t*>(
        heap_caps_malloc(BUFFER_SIZE + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    for (int index = 0; index < 2; ++index) {
        pixels_[index] = static_cast<uint8_t*>(
            heap_caps_malloc(FRAME_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    }
    if (buffer != nullptr && pixels_[0] != nullptr && pixels_[1] != nullptr) {
        return true;
    }
    releaseBuffers(buffer);
    return false;
}

// The buffers only exist while the CAM screen is used, so the weather artwork can use the PSRAM.
void CameraStream::releaseBuffers(uint8_t*& buffer)
{
    portENTER_CRITICAL(&lock_);
    ready_ = -1;
    portEXIT_CRITICAL(&lock_);
    std::free(buffer);
    buffer = nullptr;
    for (auto& pixels : pixels_) {
        std::free(pixels);
        pixels = nullptr;
    }
}

void CameraStream::run()
{
    uint8_t* buffer = nullptr;
    int failures = 0;
    int idleTicks = 0;
    uint32_t previousGeneration = generation_.load();
    for (;;) {
        if (!active_) {
            failures = 0;
            // Keep the buffers briefly: LVGL may still draw the last frame while switching screens.
            if (buffer != nullptr && ++idleTicks >= RELEASE_DELAY_TICKS) {
                releaseBuffers(buffer);
            }
            if (buffer == nullptr) {
                portENTER_CRITICAL(&lock_);
                if (!active_) {
                    artwork_->setPaused(false);
                }
                portEXIT_CRITICAL(&lock_);
            }
            vTaskDelay(IDLE_DELAY);
            continue;
        }
        idleTicks = 0;
        if (!artwork_->pausedAndIdle()) {
            vTaskDelay(IDLE_DELAY);
            continue;
        }
        const uint32_t generation = generation_.load();
        if (generation != previousGeneration) {
            failures = 0;
            previousGeneration = generation;
        }
        const Source source = sourceFor(camera_.load());
        if (source.host[0] == '\0' || source.user[0] == '\0') {
            portENTER_CRITICAL(&lock_);
            if (active_ && generation_ == generation) {
                state_ = State::NOT_CONFIGURED;
            }
            portEXIT_CRITICAL(&lock_);
            vTaskDelay(RETRY_DELAY);
            continue;
        }
        if (!wifi_->isConnected()) {
            portENTER_CRITICAL(&lock_);
            if (active_ && generation_ == generation) {
                state_ = State::CONNECTING;
            }
            portEXIT_CRITICAL(&lock_);
            vTaskDelay(RETRY_DELAY);
            continue;
        }
        if (buffer == nullptr && !allocateBuffers(buffer)) {
            ESP_LOGE(TAG, "No memory for camera buffers");
            portENTER_CRITICAL(&lock_);
            if (active_ && generation_ == generation) {
                state_ = State::ERROR;
            }
            portEXIT_CRITICAL(&lock_);
            vTaskDelay(RETRY_DELAY);
            continue;
        }

        const esp_err_t error = streamFrames(buffer, failures, generation);
        if (error != ESP_OK) {
            portENTER_CRITICAL(&lock_);
            const bool current = active_ && generation_ == generation;
            if (current && ++failures >= FAILURES_BEFORE_ERROR) {
                state_ = State::ERROR;
            }
            portEXIT_CRITICAL(&lock_);
            if (current) {
                ESP_LOGW(TAG, "Stream ended: %s", esp_err_to_name(error));
                vTaskDelay(RETRY_DELAY);
            }
        }
    }
}