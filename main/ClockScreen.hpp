// #############################################################################
// ##                                                                         ##
// ## ClockScreen.hpp                           (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "esp_err.h"
#include "lvgl.h"

class ClockScreen final {
public:
    esp_err_t create(lv_obj_t* parent);
    esp_err_t update(const char* time, const char* date) const;

private:
    lv_obj_t* timeLabel_ = nullptr;
    lv_obj_t* dateLabel_ = nullptr;
};
