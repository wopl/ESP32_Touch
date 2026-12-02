// #############################################################################
// ##                                                                         ##
// ## Application.hpp                          (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "Display.hpp"
#include "CameraStream.hpp"
#include "NinaWarningService.hpp"
#include "ScreenManager.hpp"
#include "TimeService.hpp"
#include "WifiManager.hpp"
#include "WeatherDesign/WeatherService.hpp"
#include "WeatherDesign/WeatherArtwork.hpp"
#include "WeatherDesign/IndoorService.hpp"

class Application final {
public:
    void run();

private:
    Display display_;
    CameraStream cameraStream_;
    ScreenManager screenManager_;
    WifiManager wifiManager_;
    TimeService timeService_;
    WeatherService weatherService_;
    WeatherArtwork weatherArtwork_;
    IndoorService indoorService_;
    NinaWarningService ninaWarningService_;
    char ninaWarningText_[NINA_WARNING_TEXT_CAPACITY] = {};
};
