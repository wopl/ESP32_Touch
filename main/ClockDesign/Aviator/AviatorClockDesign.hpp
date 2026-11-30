// #############################################################################
// ##                                                                         ##
// ## AviatorClockDesign.hpp                   (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include "ClockDesign/ClockDesign.hpp"

class AviatorClockDesign final : public ClockDesign {
public:
    esp_err_t create(lv_obj_t* parent) override;
    esp_err_t update(const std::tm* localTime, const std::tm* utcTime,
                     const char* status, const char* date) override;

private:
    lv_obj_t* hourHand_ = nullptr;
    lv_obj_t* minuteHand_ = nullptr;
    lv_obj_t* utcNeedle_ = nullptr;
    lv_obj_t* secondsNeedle_ = nullptr;
    lv_obj_t* infoLabel_ = nullptr;
};
