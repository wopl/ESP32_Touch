// #############################################################################
// ##                                                                         ##
// ## CameraStream.hpp                          (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "lvgl.h"

class WifiManager;
class WeatherArtwork;

// Fetches JPEG snapshots from the MOBOTIX camera while the CAM screen is active.
class CameraStream final {
public:
    enum class State : uint8_t { IDLE, NOT_CONFIGURED, CONNECTING, STREAMING, ERROR };

    esp_err_t initialize(const WifiManager& wifi, WeatherArtwork& artwork);
    void setActive(bool active);
    // Switches between the Q24 and the T24 (called from the LVGL task).
    void selectNextCamera();
    const char* cameraName() const;
    bool isActive() const { return active_.load(); }
    State state() const { return state_.load(); }
    // Called from the LVGL task. Returns a new frame or nullptr.
    const lv_image_dsc_t* takeFrame();

private:
    static void taskEntry(void* context);
    void run();
    bool allocateBuffers(uint8_t*& buffer);
    void releaseBuffers(uint8_t*& buffer);
    esp_err_t streamFrames(uint8_t* buffer, int& failures, uint32_t generation);
    esp_err_t decodeInto(int buffer, const uint8_t* jpeg, std::size_t jpegSize);

    const WifiManager* wifi_ = nullptr;
    WeatherArtwork* artwork_ = nullptr;
    std::atomic<bool> active_{false};
    std::atomic<State> state_{State::IDLE};
    std::atomic<int> camera_{0};
    std::atomic<uint32_t> generation_{0};
    lv_image_dsc_t frames_[2] = {};
    uint8_t* pixels_[2] = {};
    int front_ = 0;
    int ready_ = -1;
    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
};
