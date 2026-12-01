// #############################################################################
// ##                                                                         ##
// ## IndoorService.hpp                        (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"

#include "IndoorData.hpp"

class WifiManager;

class IndoorService final {
public:
    esp_err_t initialize(const WifiManager& wifi);
    IndoorData snapshot();

private:
    static void taskEntry(void* context);
    void run();
    esp_err_t fetch(const char* url, IndoorTemperature& temperature);

    const WifiManager* wifi_ = nullptr;
    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
    IndoorData data_;
};
