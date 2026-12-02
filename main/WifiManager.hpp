// #############################################################################
// ##                                                                         ##
// ## WifiManager.hpp                           (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <atomic>

#include "esp_err.h"
#include "esp_event.h"

class WifiManager final {
public:
    esp_err_t initialize();
    bool isInitialized() const { return initialized_; }
    bool isConnected() const { return connected_.load(); }

private:
    static void eventHandler(void* argument, esp_event_base_t eventBase,
                             int32_t eventId, void* eventData);
    void handleEvent(esp_event_base_t eventBase, int32_t eventId, void* eventData);
    void logConnectionError(esp_err_t error) const;

    std::atomic_bool connected_ = false;
    bool initialized_ = false;
};
