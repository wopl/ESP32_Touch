#pragma once

#include <cstddef>

#include "NinaWarningData.hpp"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"

class WifiManager;

class NinaWarningService final {
public:
    esp_err_t initialize(const WifiManager& wifi);
    esp_err_t snapshot(char* output, std::size_t capacity);

private:
    static void taskEntry(void* context);
    void run();
    void publish(const char* text);
    esp_err_t fetchRegion(std::size_t regionIndex, NinaWarningRegionSnapshot& result);
    esp_err_t fetchDetails(const char* id, NinaWarningDetails& details);

    const WifiManager* wifi_ = nullptr;
    NinaWarningRegionSnapshot regions_[2] = {};
    NinaWarningRegionSnapshot candidateRegion_ = {};
    char candidateText_[NINA_WARNING_TEXT_CAPACITY] = {};
    char warningText_[NINA_WARNING_TEXT_CAPACITY] = {};
    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
};
