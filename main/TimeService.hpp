// #############################################################################
// ##                                                                         ##
// ## TimeService.hpp                           (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <cstddef>
#include <ctime>
#include <sys/time.h>

#include "esp_err.h"

class TimeService final {
public:
    esp_err_t initialize();
    esp_err_t getLocalDateTime(std::tm& localTime, std::tm& utcTime,
                               char* dateBuffer, std::size_t dateBufferSize) const;
    bool isInitialized() const { return initialized_; }

private:
    static void timeSyncCallback(struct timeval* timeValue);

    bool initialized_ = false;
};
