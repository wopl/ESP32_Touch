// #############################################################################
// ##                                                                         ##
// ## WeatherService.hpp                       (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"

#include "WeatherData.hpp"

class WifiManager;

class WeatherService final {
public:
    esp_err_t initialize(const WifiManager& wifi);
    WeatherData snapshot();

private:
    static void taskEntry(void* context);
    void run();
    esp_err_t fetch(WeatherData& result);

    const WifiManager* wifi_ = nullptr;
    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
    WeatherData data_;
};
