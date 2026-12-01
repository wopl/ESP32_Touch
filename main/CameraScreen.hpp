// #############################################################################
// ##                                                                         ##
// ## CameraScreen.hpp                          (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "esp_err.h"
#include "lvgl.h"

class CameraStream;

class CameraScreen final {
public:
    esp_err_t create(lv_obj_t* parent, CameraStream& stream);
    // Hides the previous frame so a stale picture is never shown on re-entry.
    void reset();

private:
    static void timerHandler(lv_timer_t* timer);
    void refresh();

    CameraStream* stream_ = nullptr;
    lv_obj_t* image_ = nullptr;
    lv_obj_t* label_ = nullptr;
};
