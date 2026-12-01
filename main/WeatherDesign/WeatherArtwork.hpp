#pragma once

#include <cstdint>

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"

class WifiManager;

class WeatherArtwork final {
public:
    esp_err_t initialize(const WifiManager& wifi);
    void setPaused(bool paused);
    bool pausedAndIdle();
    void request(int scene);
    uint8_t* take(int scene);

private:
    static void taskEntry(void* context);
    void run();
    esp_err_t download(int scene, uint8_t*& pixels);

    const WifiManager* wifi_ = nullptr;
    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
    int requested_ = -1;
    int readyScene_ = -1;
    uint8_t* readyPixels_ = nullptr;
    bool paused_ = false;
    bool downloading_ = false;
};
