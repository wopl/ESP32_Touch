// #############################################################################
// ##                                                                         ##
// ## MessageScreen.hpp                         (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "esp_err.h"
#include "lvgl.h"

class MessageScreen final {
public:
    esp_err_t create(lv_obj_t* parent, const char* message) const;
};
