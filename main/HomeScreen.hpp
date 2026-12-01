// #############################################################################
// ##                                                                         ##
// ## HomeScreen.hpp                           (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "esp_err.h"
#include "lvgl.h"

class HomeScreen final {
public:
    static constexpr unsigned AREA_COUNT = 4;

    esp_err_t create(lv_obj_t* parent, lv_event_cb_t callback, void* userData);
    int areaFor(const lv_obj_t* object) const;

private:
    lv_obj_t* icons_[AREA_COUNT] = {};
};
