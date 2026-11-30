// #############################################################################
// ##                                                                         ##
// ## main.cpp                                 (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "Application.hpp"

extern "C" void app_main(void)
{
    static Application application;
    application.run();
}
