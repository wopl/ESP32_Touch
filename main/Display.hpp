// #############################################################################
// ##                                                                         ##
// ## Display.hpp                              (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <cstdint>

#include "esp_err.h"

class Display final {
public:
    class LockGuard final {
    public:
        explicit LockGuard(Display& display, uint32_t timeoutMs = 0);
        ~LockGuard();

        LockGuard(const LockGuard&) = delete;
        LockGuard& operator=(const LockGuard&) = delete;

        esp_err_t status() const { return status_; }

    private:
        Display& display_;
        esp_err_t status_;
    };

    Display() = default;
    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    esp_err_t initialize();
    esp_err_t getBrightness(int& percent) const;
    esp_err_t setBrightness(int percent);

private:
    esp_err_t lock(uint32_t timeoutMs);
    void unlock();

    bool initialized_ = false;
};
