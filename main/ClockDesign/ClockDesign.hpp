// #############################################################################
// ##                                                                         ##
// ## ClockDesign.hpp                           (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <ctime>

#include "esp_err.h"
#include "lvgl.h"

class ClockDesign {
public:
    virtual ~ClockDesign() = default;

    virtual esp_err_t create(lv_obj_t* parent) = 0;
    virtual esp_err_t update(const std::tm* localTime, const std::tm* utcTime,
                             const char* status, const char* date) = 0;
};
