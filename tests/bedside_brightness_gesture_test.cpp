#include "../main/ClockDesign/Bedside/BedsideBrightnessGesture.hpp"

#include <cassert>

int main()
{
    BedsideBrightnessGesture gesture;
    int brightness = 50;

    gesture.begin(100, 100, brightness);
    assert(!gesture.move(105, 106, brightness));
    assert(brightness == 50);
    assert(!gesture.dragged());
    assert(!gesture.move(130, 108, brightness));
    assert(!gesture.move(130, 150, brightness));
    assert(!gesture.dragged());

    gesture.begin(100, 200, brightness);
    assert(gesture.move(100, 0, brightness));
    assert(brightness == 100);
    assert(gesture.dragged());
    gesture.end();
    assert(!gesture.move(100, -100, brightness));
    assert(gesture.dragged());

    gesture.begin(100, 0, 5);
    brightness = 5;
    assert(gesture.move(100, 200, brightness));
    assert(brightness == 1);
    gesture.reset();
    assert(!gesture.dragged());
    assert(!gesture.move(100, 400, brightness));
}
