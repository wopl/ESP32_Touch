// #############################################################################
// ##                                                                         ##
// ## BedsideBrightnessGesture.hpp             (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

class BedsideBrightnessGesture final {
public:
    void begin(int x, int y, int brightness);
    bool move(int x, int y, int& brightness);
    void end();
    void reset();
    bool dragged() const { return dragged_; }

private:
    enum class Axis { pending, horizontal, vertical };

    int startX_ = 0;
    int startY_ = 0;
    int startBrightness_ = 8;
    Axis axis_ = Axis::pending;
    bool active_ = false;
    bool dragged_ = false;
};
