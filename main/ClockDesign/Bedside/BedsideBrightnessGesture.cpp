// #############################################################################
// ##                                                                         ##
// ## BedsideBrightnessGesture.cpp             (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "BedsideBrightnessGesture.hpp"

#include <algorithm>
#include <cstdlib>

namespace {
constexpr int MIN_BRIGHTNESS = 1;
constexpr int MAX_BRIGHTNESS = 100;
constexpr int FULL_RANGE_DRAG_PIXELS = 200;
constexpr int DRAG_THRESHOLD_PIXELS = 12;
}

void BedsideBrightnessGesture::begin(int x, int y, int brightness)
{
    startX_ = x;
    startY_ = y;
    startBrightness_ = brightness;
    axis_ = Axis::pending;
    active_ = true;
    dragged_ = false;
}

bool BedsideBrightnessGesture::move(int x, int y, int& brightness)
{
    if (!active_) {
        return false;
    }

    const int dx = x - startX_;
    const int dy = y - startY_;
    if (axis_ == Axis::pending) {
        if (std::max(std::abs(dx), std::abs(dy)) < DRAG_THRESHOLD_PIXELS) {
            return false;
        }
        axis_ = std::abs(dy) > std::abs(dx) ? Axis::vertical : Axis::horizontal;
    }
    if (axis_ != Axis::vertical) {
        return false;
    }
    dragged_ = true;

    const int distance = -dy;
    const int change = (std::abs(distance) * (MAX_BRIGHTNESS - MIN_BRIGHTNESS) +
                        FULL_RANGE_DRAG_PIXELS / 2) / FULL_RANGE_DRAG_PIXELS;
    const int requested = startBrightness_ + (distance >= 0 ? change : -change);
    brightness = std::max(MIN_BRIGHTNESS, std::min(requested, MAX_BRIGHTNESS));
    return true;
}

void BedsideBrightnessGesture::end()
{
    active_ = false;
}

void BedsideBrightnessGesture::reset()
{
    active_ = false;
    dragged_ = false;
}
