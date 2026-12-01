// #############################################################################
// ##                                                                         ##
// ## WeatherArtwork.hpp                       (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <cstdint>

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "WeatherScene.hpp"

class WifiManager;

class WeatherArtwork final {
public:
    esp_err_t initialize(const WifiManager& wifi);
    void setPaused(bool paused);
    bool pausedAndIdle();
    void request(unsigned design, int scene);
    uint8_t* take(unsigned design, int scene);

private:
    static void taskEntry(void* context);
    void run();
    esp_err_t download(int scene, uint8_t*& pixels);

    const WifiManager* wifi_ = nullptr;
    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
    int requested_[WEATHER_DESIGN_COUNT] = {-1, -1};
    int readyScene_[WEATHER_DESIGN_COUNT] = {-1, -1};
    uint8_t* readyPixels_[WEATHER_DESIGN_COUNT] = {};
    uint32_t generation_[WEATHER_DESIGN_COUNT] = {};
    bool paused_ = false;
    bool downloading_ = false;
};
