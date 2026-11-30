// #############################################################################
// ##                                                                         ##
// ## Display.cpp                              (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "Display.hpp"

#include "bsp/display.h"
#include "bsp/esp-bsp.h"

esp_err_t Display::initialize()
{
    if (initialized_) {
        return ESP_OK;
    }

    if (bsp_display_start() == nullptr) {
        return ESP_FAIL;
    }

    initialized_ = true;
    return ESP_OK;
}

esp_err_t Display::lock(uint32_t timeoutMs)
{
    if (!initialized_) {
        return ESP_ERR_INVALID_STATE;
    }

    return bsp_display_lock(timeoutMs) ? ESP_OK : ESP_ERR_TIMEOUT;
}

void Display::unlock()
{
    bsp_display_unlock();
}

Display::LockGuard::LockGuard(Display& display, uint32_t timeoutMs)
    : display_(display),
      status_(display_.lock(timeoutMs))
{
}

Display::LockGuard::~LockGuard()
{
    if (status_ == ESP_OK) {
        display_.unlock();
    }
}
