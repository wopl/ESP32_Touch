// #############################################################################
// ##                                                                         ##
// ## Application.hpp                          (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "Display.hpp"
#include "ScreenManager.hpp"
#include "TimeService.hpp"
#include "WifiManager.hpp"

class Application final {
public:
    void run();

private:
    Display display_;
    ScreenManager screenManager_;
    WifiManager wifiManager_;
    TimeService timeService_;
};
