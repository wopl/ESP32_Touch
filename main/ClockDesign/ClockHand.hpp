// #############################################################################
// ##                                                                         ##
// ## ClockHand.hpp                            (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <cmath>
#include <cstdint>

#include "lvgl.h"

inline void setClockHand(lv_obj_t* hand, double value, double units)
{
    const int32_t angle = static_cast<int32_t>(std::lround(value * 3600.0 / units)) % 3600;
    lv_image_set_rotation(hand, angle);
}
