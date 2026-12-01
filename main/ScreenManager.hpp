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

#include "ClockDesign/Aviator/AviatorClockDesign.hpp"
#include "ClockDesign/Bedside/BedsideClockDesign.hpp"
#include "ClockDesign/ClockDesign.hpp"
#include "ClockDesign/Locomotive/LocomotiveClockDesignV2.hpp"
#include "CameraScreen.hpp"
#include "HomeScreen.hpp"
#include "WeatherDesign/WeatherScreen.hpp"

class Display;
class CameraStream;
class WeatherArtwork;

class ScreenManager final {
public:
    esp_err_t initialize(Display& display, WeatherArtwork& artwork, CameraStream& camera);
    esp_err_t updateClock(Display& display, const std::tm* localTime,
                          const std::tm* utcTime, const char* status, const char* date,
                          const WeatherData& weather, const IndoorData& indoor);

private:
    static void gestureEventHandler(lv_event_t* event);
    static void tapEventHandler(lv_event_t* event);
    static void homeScreenTapEventHandler(lv_event_t* event);
    static void bedsideTouchEventHandler(lv_event_t* event);
    void handleGesture(lv_dir_t direction);
    void handleHomeScreenTap(const lv_obj_t* object);
    esp_err_t showScreen(std::size_t screenIndex);
    esp_err_t adjustBedsideBrightness(const lv_point_t& point);

    enum class DragAxis { pending, horizontal, vertical };

    static constexpr std::size_t HOME_SCREEN = 0;
    static constexpr std::size_t WEATHER_SCREEN = 1;
    static constexpr std::size_t FIRST_CLOCK = 2;
    static constexpr std::size_t CLOCK_DESIGN_COUNT = 3;
    static constexpr std::size_t REGULAR_CLOCK_COUNT = 2;
    static constexpr std::size_t BEDSIDE_SCREEN = FIRST_CLOCK + REGULAR_CLOCK_COUNT;
    static constexpr std::size_t CAM_SCREEN = FIRST_CLOCK + CLOCK_DESIGN_COUNT;
    static constexpr std::size_t SCREEN_COUNT = CAM_SCREEN + 1;

    HomeScreen homeScreen_;
    CameraScreen cameraScreen_;
    WeatherScreen weatherScreen_;
    LocomotiveClockDesignV2 locomotiveClockV2_;
    AviatorClockDesign aviatorClock_;
    BedsideClockDesign bedsideClock_;
    ClockDesign* clockDesigns_[CLOCK_DESIGN_COUNT] = {
        &locomotiveClockV2_, &aviatorClock_, &bedsideClock_
    };
    lv_obj_t* screens_[SCREEN_COUNT] = {};
    Display* display_ = nullptr;
    CameraStream* camera_ = nullptr;
    std::size_t activeScreen_ = HOME_SCREEN;
    std::size_t selectedClock_ = 0;
    int bedsideBrightness_ = 8;
    int normalBrightness_ = 100;
    lv_point_t bedsidePressPoint_ = {};
    int bedsidePressBrightness_ = 8;
    DragAxis bedsideDragAxis_ = DragAxis::pending;
    bool bedsidePressActive_ = false;
    bool bedsideDragged_ = false;
    bool initialized_ = false;
};
