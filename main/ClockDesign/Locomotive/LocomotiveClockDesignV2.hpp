// #############################################################################
// ##                                                                         ##
// ## LocomotiveClockDesignV2.hpp              (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "ClockDesign/ClockDesign.hpp"

class LocomotiveClockDesignV2 final : public ClockDesign {
public:
    esp_err_t create(lv_obj_t* parent) override;
    esp_err_t update(const std::tm* localTime, const std::tm* utcTime,
                     const char* status, const char* date) override;

private:
    enum class HandStyle {
        hour,
        minute,
        seconds,
        day,
    };

    struct HandLayers {
        lv_obj_t* outline = nullptr;
        lv_obj_t* metal = nullptr;
        lv_obj_t* spine = nullptr;
        lv_obj_t* glint = nullptr;
        lv_obj_t* headOutline = nullptr;
        lv_obj_t* headMetal = nullptr;
        HandStyle style = HandStyle::hour;
        double angle = 0.0;
        int32_t length = 0;
        int32_t center = 0;
        int32_t width = 0;
        lv_point_precise_t outlinePoints[2] = {};
        lv_point_precise_t metalPoints[2] = {};
        lv_point_precise_t spinePoints[2] = {};
        lv_point_precise_t glintPoints[2] = {};
        lv_point_precise_t headOutlinePoints[11] = {};
        lv_point_precise_t headMetalPoints[2] = {};
    };

    struct MainHandPoints {
        lv_point_precise_t outline[30] = {};
        lv_point_precise_t fill[96] = {};
    };

    esp_err_t createHand(lv_obj_t* parent, HandLayers& hand, HandStyle style,
                         int32_t length, int32_t center, int32_t width);
    static void setHand(HandLayers& hand, double value, double units,
                        MainHandPoints* mainPoints);
    void setHands(const std::tm* localTime);

    lv_obj_t* mainHandLayer_ = nullptr;
    lv_obj_t* secondsDial_ = nullptr;
    lv_obj_t* dayDial_ = nullptr;
    lv_obj_t* infoLabel_ = nullptr;
    HandLayers hourHand_;
    HandLayers minuteHand_;
    HandLayers secondsHand_;
    HandLayers dayHand_;
    MainHandPoints hourPoints_;
    MainHandPoints minutePoints_;
};
