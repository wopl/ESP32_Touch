// #############################################################################
// ##                                                                         ##
// ## Application.hpp                          (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "Display.hpp"
#include "ScreenManager.hpp"

class Application final {
public:
    void run();

private:
    Display display_;
    ScreenManager screenManager_;
};
