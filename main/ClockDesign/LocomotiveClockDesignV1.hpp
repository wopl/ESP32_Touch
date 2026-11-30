// #############################################################################
// ##                                                                         ##
// ## LocomotiveClockDesignV1.hpp              (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "ClockDesign.hpp"

class LocomotiveClockDesignV1 final : public ClockDesign {
public:
    esp_err_t create(lv_obj_t* parent) override;
    esp_err_t update(const std::tm* localTime, const char* status,
                     const char* date) override;

private:
    struct HandLayers {
        lv_obj_t* shadow = nullptr;
        lv_obj_t* metal = nullptr;
        lv_obj_t* highlight = nullptr;
        lv_point_precise_t points[2] = {};
    };

    esp_err_t createHand(lv_obj_t* parent, HandLayers& hand, uint32_t shadowColor,
                         uint32_t metalColor, uint32_t highlightColor,
                         int32_t shadowWidth, int32_t metalWidth, int32_t highlightWidth);
    static void setHand(HandLayers& hand, double value, double units,
                        int32_t length, int32_t center);
    void setHands(const std::tm* localTime);

    lv_obj_t* mainHandLayer_ = nullptr;
    lv_obj_t* secondsDial_ = nullptr;
    lv_obj_t* dayDial_ = nullptr;
    lv_obj_t* infoLabel_ = nullptr;
    HandLayers hourHand_;
    HandLayers minuteHand_;
    HandLayers secondsHand_;
    HandLayers dayHand_;
};
