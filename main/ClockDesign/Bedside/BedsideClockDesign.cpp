// #############################################################################
// ##                                                                         ##
// ## BedsideClockDesign.cpp                   (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "BedsideClockDesign.hpp"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <initializer_list>

extern "C" const uint8_t _binary_bedside_clock_background_rgb565_bin_start[];
extern "C" const uint8_t _binary_bedside_clock_hour_hand_argb8888_bin_start[];
extern "C" const uint8_t _binary_bedside_clock_minute_hand_argb8888_bin_start[];
extern "C" const uint8_t _binary_bedside_clock_pivot_argb8888_bin_start[];
extern "C" const uint8_t _binary_bedside_clock_day_background_rgb565_bin_start[];
extern "C" const uint8_t _binary_bedside_clock_day_hour_hand_argb8888_bin_start[];
extern "C" const uint8_t _binary_bedside_clock_day_minute_hand_argb8888_bin_start[];
extern "C" const uint8_t _binary_bedside_clock_day_pivot_argb8888_bin_start[];

namespace {
constexpr int32_t SCREEN_SIZE = 480;
constexpr int32_t CENTER_X = 240;
constexpr int32_t CENTER_Y = 233;
constexpr int32_t HAND_WIDTH = 32;
constexpr int32_t HAND_HEIGHT = 150;
constexpr int32_t HAND_PIVOT_X = 16;
constexpr int32_t HAND_PIVOT_Y = 145;
constexpr const char* DAYS[] = {
    "Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"
};
constexpr const char* MONTHS[] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC",
};

lv_image_dsc_t backgroundDescriptor(const uint8_t* pixels)
{
    return {
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_RGB565,
            .flags = 0,
            .w = SCREEN_SIZE,
            .h = SCREEN_SIZE,
            .stride = SCREEN_SIZE * 2,
            .reserved_2 = 0,
        },
        .data_size = SCREEN_SIZE * SCREEN_SIZE * 2,
        .data = pixels,
        .reserved = nullptr,
        .reserved_2 = nullptr,
    };
}

const lv_image_dsc_t BACKGROUND = backgroundDescriptor(_binary_bedside_clock_background_rgb565_bin_start);
const lv_image_dsc_t DAY_BACKGROUND =
    backgroundDescriptor(_binary_bedside_clock_day_background_rgb565_bin_start);

lv_image_dsc_t handDescriptor(const uint8_t* pixels)
{
    return {
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_ARGB8888,
            .flags = 0,
            .w = HAND_WIDTH,
            .h = HAND_HEIGHT,
            .stride = HAND_WIDTH * 4,
            .reserved_2 = 0,
        },
        .data_size = HAND_WIDTH * HAND_HEIGHT * 4,
        .data = pixels,
        .reserved = nullptr,
        .reserved_2 = nullptr,
    };
}

const lv_image_dsc_t HOUR_HAND = handDescriptor(_binary_bedside_clock_hour_hand_argb8888_bin_start);
const lv_image_dsc_t MINUTE_HAND =
    handDescriptor(_binary_bedside_clock_minute_hand_argb8888_bin_start);
const lv_image_dsc_t DAY_HOUR_HAND =
    handDescriptor(_binary_bedside_clock_day_hour_hand_argb8888_bin_start);
const lv_image_dsc_t DAY_MINUTE_HAND =
    handDescriptor(_binary_bedside_clock_day_minute_hand_argb8888_bin_start);

lv_image_dsc_t pivotDescriptor(const uint8_t* pixels)
{
    return {
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_ARGB8888,
            .flags = 0,
            .w = 31,
            .h = 31,
            .stride = 31 * 4,
            .reserved_2 = 0,
        },
        .data_size = 31 * 31 * 4,
        .data = pixels,
        .reserved = nullptr,
        .reserved_2 = nullptr,
    };
}

const lv_image_dsc_t PIVOT = pivotDescriptor(_binary_bedside_clock_pivot_argb8888_bin_start);
const lv_image_dsc_t DAY_PIVOT =
    pivotDescriptor(_binary_bedside_clock_day_pivot_argb8888_bin_start);

lv_obj_t* createImage(lv_obj_t* parent, const lv_image_dsc_t& image, int32_t x, int32_t y)
{
    lv_obj_t* object = lv_image_create(parent);
    if (object == nullptr) {
        return nullptr;
    }
    lv_obj_remove_style_all(object);
    lv_image_set_src(object, &image);
    lv_obj_set_pos(object, x, y);
    lv_obj_add_flag(object, LV_OBJ_FLAG_GESTURE_BUBBLE);
    return object;
}

lv_obj_t* createHand(lv_obj_t* parent, const lv_image_dsc_t& image)
{
    lv_obj_t* hand = createImage(parent, image, CENTER_X - HAND_PIVOT_X,
                                 CENTER_Y - HAND_PIVOT_Y);
    if (hand == nullptr) {
        return nullptr;
    }
    lv_image_set_pivot(hand, HAND_PIVOT_X, HAND_PIVOT_Y);
    return hand;
}

void setHand(lv_obj_t* hand, double value, double units)
{
    const int32_t angle = static_cast<int32_t>(std::lround(value * 3600.0 / units)) % 3600;
    lv_image_set_rotation(hand, angle);
}
}

esp_err_t BedsideClockDesign::create(lv_obj_t* parent)
{
    if (parent == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    lv_obj_t* background = createImage(parent, BACKGROUND, 0, 0);
    dayBackground_ = createImage(parent, DAY_BACKGROUND, 0, 0);
    if (background == nullptr || dayBackground_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    infoLabel_ = lv_label_create(parent);
    dateLabel_ = lv_label_create(parent);
    if (infoLabel_ == nullptr || dateLabel_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    for (lv_obj_t* label : {infoLabel_, dateLabel_}) {
        lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_CLIP);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_add_flag(label, LV_OBJ_FLAG_GESTURE_BUBBLE);
    }
    lv_obj_set_style_text_font(infoLabel_, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_font(dateLabel_, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_set_size(infoLabel_, 136, 20);
    lv_obj_set_pos(infoLabel_, 172, 296);
    lv_obj_set_size(dateLabel_, 136, 18);
    lv_obj_set_pos(dateLabel_, 172, 318);

    hourHand_ = createHand(parent, HOUR_HAND);
    dayHourHand_ = createHand(parent, DAY_HOUR_HAND);
    minuteHand_ = createHand(parent, MINUTE_HAND);
    dayMinuteHand_ = createHand(parent, DAY_MINUTE_HAND);
    lv_obj_t* pivot = createImage(parent, PIVOT, CENTER_X - 15, CENTER_Y - 15);
    dayPivot_ = createImage(parent, DAY_PIVOT, CENTER_X - 15, CENTER_Y - 15);
    if (hourHand_ == nullptr || dayHourHand_ == nullptr || minuteHand_ == nullptr ||
        dayMinuteHand_ == nullptr || pivot == nullptr || dayPivot_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    const esp_err_t error = setBrightness(8);
    if (error != ESP_OK) {
        return error;
    }
    return update(nullptr, nullptr, "SYNCING NTP", "");
}

esp_err_t BedsideClockDesign::setBrightness(int percent)
{
    if (dayBackground_ == nullptr || dayHourHand_ == nullptr || dayMinuteHand_ == nullptr ||
        dayPivot_ == nullptr || infoLabel_ == nullptr || dateLabel_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    if (percent < 1 || percent > 100) {
        return ESP_ERR_INVALID_ARG;
    }
    const uint8_t blend = percent <= 8 ? 0 : (percent - 8) * 255 / 92;
    for (lv_obj_t* image : {dayBackground_, dayHourHand_, dayMinuteHand_, dayPivot_}) {
        lv_obj_set_style_image_opa(image, blend, LV_PART_MAIN);
    }
    const lv_color_t textColor = lv_color_mix(lv_color_hex(0xff665a),
                                               lv_color_hex(0x482017), blend);
    lv_obj_set_style_text_color(infoLabel_, textColor, LV_PART_MAIN);
    lv_obj_set_style_text_color(dateLabel_, textColor, LV_PART_MAIN);
    return ESP_OK;
}

esp_err_t BedsideClockDesign::update(const std::tm* localTime, const std::tm* utcTime,
                                     const char* status, const char* date)
{
    if (hourHand_ == nullptr || dayHourHand_ == nullptr || minuteHand_ == nullptr ||
        dayMinuteHand_ == nullptr || infoLabel_ == nullptr || dateLabel_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    if (status == nullptr || date == nullptr || (localTime == nullptr) != (utcTime == nullptr)) {
        return ESP_ERR_INVALID_ARG;
    }

    if (localTime == nullptr) {
        lv_obj_add_flag(hourHand_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(dayHourHand_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(minuteHand_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(dayMinuteHand_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(dateLabel_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_pos(infoLabel_, 172, 307);
        lv_label_set_text(infoLabel_, status);
        return ESP_OK;
    }
    if (localTime->tm_wday < 0 || localTime->tm_wday >= 7 ||
        localTime->tm_mon < 0 || localTime->tm_mon >= 12 ||
        localTime->tm_mday < 1 || localTime->tm_mday > 31) {
        return ESP_ERR_INVALID_ARG;
    }

    char dateText[8] = {};
    const int count = std::snprintf(dateText, sizeof(dateText), "%02d %s",
                                    localTime->tm_mday, MONTHS[localTime->tm_mon]);
    if (count < 0 || static_cast<std::size_t>(count) >= sizeof(dateText)) {
        return ESP_ERR_INVALID_SIZE;
    }
    lv_obj_set_pos(infoLabel_, 172, 296);
    lv_label_set_text(infoLabel_, DAYS[localTime->tm_wday]);
    lv_label_set_text(dateLabel_, dateText);
    lv_obj_remove_flag(dateLabel_, LV_OBJ_FLAG_HIDDEN);
    setHand(hourHand_, localTime->tm_hour % 12 + localTime->tm_min / 60.0 +
                         localTime->tm_sec / 3600.0, 12.0);
    setHand(dayHourHand_, localTime->tm_hour % 12 + localTime->tm_min / 60.0 +
                            localTime->tm_sec / 3600.0, 12.0);
    setHand(minuteHand_, localTime->tm_min + localTime->tm_sec / 60.0, 60.0);
    setHand(dayMinuteHand_, localTime->tm_min + localTime->tm_sec / 60.0, 60.0);
    lv_obj_remove_flag(hourHand_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(dayHourHand_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(minuteHand_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(dayMinuteHand_, LV_OBJ_FLAG_HIDDEN);
    return ESP_OK;
}
