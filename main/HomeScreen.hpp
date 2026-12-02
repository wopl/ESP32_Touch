// #############################################################################
// ##                                                                         ##
// ## HomeScreen.hpp                           (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <ctime>

#include "esp_err.h"
#include "lvgl.h"

class HomeScreen final {
public:
    static constexpr unsigned AREA_COUNT = 4;

    esp_err_t create(lv_obj_t* parent, lv_event_cb_t callback, void* userData);
    int areaFor(const lv_obj_t* object) const;
    void updateClock(const std::tm* localTime);

private:
    static constexpr unsigned HAND_COUNT = 3;
    lv_obj_t* icons_[AREA_COUNT] = {};
    lv_obj_t* hands_[HAND_COUNT] = {};
};
