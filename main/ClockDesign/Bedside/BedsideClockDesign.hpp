// #############################################################################
// ##                                                                         ##
// ## BedsideClockDesign.hpp                   (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "ClockDesign/ClockDesign.hpp"

class BedsideClockDesign final : public ClockDesign {
public:
    esp_err_t create(lv_obj_t* parent) override;
    esp_err_t update(const std::tm* localTime, const std::tm* utcTime,
                     const char* status, const char* date) override;
    esp_err_t setBrightness(int percent);

private:
    lv_obj_t* hourHand_ = nullptr;
    lv_obj_t* minuteHand_ = nullptr;
    lv_obj_t* dayBackground_ = nullptr;
    lv_obj_t* dayHourHand_ = nullptr;
    lv_obj_t* dayMinuteHand_ = nullptr;
    lv_obj_t* dayPivot_ = nullptr;
    lv_obj_t* infoLabel_ = nullptr;
    lv_obj_t* dateLabel_ = nullptr;
};
