// #############################################################################
// ##                                                                         ##
// ## ScreenManager.hpp                         (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <cstddef>

#include "esp_err.h"
#include "lvgl.h"

#include "ClockScreen.hpp"
#include "MessageScreen.hpp"

class Display;

class ScreenManager final {
public:
    esp_err_t initialize(Display& display);
    esp_err_t updateClock(Display& display, const char* time, const char* date);

private:
    static void gestureEventHandler(lv_event_t* event);
    void handleGesture(lv_dir_t direction);

    static constexpr std::size_t FIRST_SCREEN = 0;
    static constexpr std::size_t SECOND_SCREEN = 1;
    static constexpr std::size_t SCREEN_COUNT = 2;

    MessageScreen messageScreen_;
    ClockScreen clockScreen_;
    lv_obj_t* screens_[SCREEN_COUNT] = {nullptr, nullptr};
    std::size_t activeScreen_ = FIRST_SCREEN;
    bool initialized_ = false;
};
