// #############################################################################
// ##                                                                         ##
// ## ScreenManager.hpp                         (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <cstddef>
#include <ctime>

#include "esp_err.h"
#include "lvgl.h"

#include "ClockDesign/AviatorClockDesign.hpp"
#include "ClockDesign/ClockDesign.hpp"
#include "ClockDesign/LocomotiveClockDesignV2.hpp"
#include "MessageScreen.hpp"

class Display;

class ScreenManager final {
public:
    esp_err_t initialize(Display& display);
    esp_err_t updateClock(Display& display, const std::tm* localTime,
                          const std::tm* utcTime, const char* status, const char* date);

private:
    static void gestureEventHandler(lv_event_t* event);
    static void tapEventHandler(lv_event_t* event);
    void handleGesture(lv_dir_t direction);

    static constexpr std::size_t FIRST_SCREEN = 0;
    static constexpr std::size_t CLOCK_DESIGN_COUNT = 2;
    static constexpr std::size_t SCREEN_COUNT = CLOCK_DESIGN_COUNT + 1;

    MessageScreen messageScreen_;
    LocomotiveClockDesignV2 locomotiveClockV2_;
    AviatorClockDesign aviatorClock_;
    ClockDesign* clockDesigns_[CLOCK_DESIGN_COUNT] = {&locomotiveClockV2_, &aviatorClock_};
    lv_obj_t* screens_[SCREEN_COUNT] = {};
    std::size_t activeScreen_ = FIRST_SCREEN;
    std::size_t selectedClock_ = 0;
    bool initialized_ = false;
};
