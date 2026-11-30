// #############################################################################
// ##                                                                         ##
// ## AviatorClockDesign.cpp                   (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "AviatorClockDesign.hpp"

#include <cmath>
#include <cstddef>
#include <cstdio>

extern "C" const uint8_t _binary_aviator_clock_background_rgb565_bin_start[];
extern "C" const uint8_t _binary_aviator_clock_pivot_argb8888_bin_start[];
extern "C" const uint8_t _binary_aviator_clock_hour_hand_argb8888_bin_start[];
extern "C" const uint8_t _binary_aviator_clock_minute_hand_argb8888_bin_start[];
extern "C" const uint8_t _binary_aviator_clock_utc_hand_argb8888_bin_start[];
extern "C" const uint8_t _binary_aviator_clock_seconds_hand_argb8888_bin_start[];

namespace {
constexpr int32_t SCREEN_SIZE = 480;
constexpr int32_t CENTER_X = 239;
constexpr int32_t CENTER_Y = 223;
constexpr int32_t HAND_WIDTH = 41;
constexpr int32_t HAND_HEIGHT = 145;
constexpr int32_t SECONDS_HEIGHT = 175;
constexpr int32_t HAND_PIVOT_X = 20;
constexpr int32_t HAND_PIVOT_Y = 140;
constexpr int32_t SECONDS_PIVOT_Y = 145;
constexpr const char* MONTHS[] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC",
};

const lv_image_dsc_t BACKGROUND = {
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
    .data = _binary_aviator_clock_background_rgb565_bin_start,
    .reserved = nullptr,
    .reserved_2 = nullptr,
};

const lv_image_dsc_t PIVOT = {
    .header = {
        .magic = LV_IMAGE_HEADER_MAGIC,
        .cf = LV_COLOR_FORMAT_ARGB8888,
        .flags = 0,
        .w = 33,
        .h = 33,
        .stride = 33 * 4,
        .reserved_2 = 0,
    },
    .data_size = 33 * 33 * 4,
    .data = _binary_aviator_clock_pivot_argb8888_bin_start,
    .reserved = nullptr,
    .reserved_2 = nullptr,
};

lv_image_dsc_t handDescriptor(const uint8_t* pixels, int32_t height)
{
    return {
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_ARGB8888,
            .flags = 0,
            .w = HAND_WIDTH,
            .h = static_cast<uint32_t>(height),
            .stride = HAND_WIDTH * 4,
            .reserved_2 = 0,
        },
        .data_size = static_cast<uint32_t>(HAND_WIDTH * height * 4),
        .data = pixels,
        .reserved = nullptr,
        .reserved_2 = nullptr,
    };
}

const lv_image_dsc_t HOUR_HAND =
    handDescriptor(_binary_aviator_clock_hour_hand_argb8888_bin_start, HAND_HEIGHT);
const lv_image_dsc_t MINUTE_HAND =
    handDescriptor(_binary_aviator_clock_minute_hand_argb8888_bin_start, HAND_HEIGHT);
const lv_image_dsc_t UTC_HAND =
    handDescriptor(_binary_aviator_clock_utc_hand_argb8888_bin_start, HAND_HEIGHT);
const lv_image_dsc_t SECONDS_HAND =
    handDescriptor(_binary_aviator_clock_seconds_hand_argb8888_bin_start, SECONDS_HEIGHT);

lv_obj_t* createHand(lv_obj_t* parent, const lv_image_dsc_t& image, int32_t pivotY)
{
    lv_obj_t* hand = lv_image_create(parent);
    if (hand == nullptr) {
        return nullptr;
    }
    lv_obj_remove_style_all(hand);
    lv_image_set_src(hand, &image);
    lv_obj_set_pos(hand, CENTER_X - HAND_PIVOT_X, CENTER_Y - pivotY);
    lv_image_set_pivot(hand, HAND_PIVOT_X, pivotY);
    lv_obj_add_flag(hand, LV_OBJ_FLAG_GESTURE_BUBBLE);
    return hand;
}

void setHand(lv_obj_t* hand, double value, double units)
{
    const int32_t angle = static_cast<int32_t>(std::lround(value * 3600.0 / units)) % 3600;
    lv_image_set_rotation(hand, angle);
}
}

esp_err_t AviatorClockDesign::create(lv_obj_t* parent)
{
    if (parent == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    lv_obj_t* background = lv_image_create(parent);
    if (background == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_obj_remove_style_all(background);
    lv_image_set_src(background, &BACKGROUND);
    lv_obj_set_pos(background, 0, 0);
    lv_obj_add_flag(background, LV_OBJ_FLAG_GESTURE_BUBBLE);

    infoLabel_ = lv_label_create(parent);
    if (infoLabel_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_label_set_long_mode(infoLabel_, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_style_text_align(infoLabel_, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(infoLabel_, lv_color_hex(0xCEAB7A), LV_PART_MAIN);
    lv_obj_set_style_text_font(infoLabel_, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_add_flag(infoLabel_, LV_OBJ_FLAG_GESTURE_BUBBLE);

    utcNeedle_ = createHand(parent, UTC_HAND, HAND_PIVOT_Y);
    hourHand_ = createHand(parent, HOUR_HAND, HAND_PIVOT_Y);
    minuteHand_ = createHand(parent, MINUTE_HAND, HAND_PIVOT_Y);
    secondsNeedle_ = createHand(parent, SECONDS_HAND, SECONDS_PIVOT_Y);
    lv_obj_t* pivot = lv_image_create(parent);
    if (utcNeedle_ == nullptr || hourHand_ == nullptr || minuteHand_ == nullptr ||
        secondsNeedle_ == nullptr || pivot == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_obj_remove_style_all(pivot);
    lv_image_set_src(pivot, &PIVOT);
    lv_obj_set_pos(pivot, CENTER_X - 16, CENTER_Y - 16);
    lv_obj_add_flag(pivot, LV_OBJ_FLAG_GESTURE_BUBBLE);
    return update(nullptr, nullptr, "SYNCING NTP", "");
}

esp_err_t AviatorClockDesign::update(const std::tm* localTime, const std::tm* utcTime,
                                     const char* status, const char* date)
{
    if (infoLabel_ == nullptr || hourHand_ == nullptr || minuteHand_ == nullptr ||
        utcNeedle_ == nullptr || secondsNeedle_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    if (status == nullptr || date == nullptr || (localTime == nullptr) != (utcTime == nullptr)) {
        return ESP_ERR_INVALID_ARG;
    }

    lv_obj_t* hands[] = {hourHand_, minuteHand_, utcNeedle_, secondsNeedle_};
    if (localTime == nullptr) {
        for (lv_obj_t* hand : hands) {
            lv_obj_add_flag(hand, LV_OBJ_FLAG_HIDDEN);
        }
        lv_obj_set_size(infoLabel_, 180, 20);
        lv_obj_set_pos(infoLabel_, 149, 264);
        lv_label_set_text(infoLabel_, status);
        return ESP_OK;
    }
    if (localTime->tm_mon < 0 || localTime->tm_mon >= 12 ||
        localTime->tm_mday < 1 || localTime->tm_mday > 31) {
        return ESP_ERR_INVALID_ARG;
    }

    char dateText[7] = {};
    const int count = std::snprintf(dateText, sizeof(dateText), "%s %02d",
                                    MONTHS[localTime->tm_mon], localTime->tm_mday);
    if (count < 0 || static_cast<std::size_t>(count) >= sizeof(dateText)) {
        return ESP_ERR_INVALID_SIZE;
    }
    lv_obj_set_size(infoLabel_, 52, 18);
    lv_obj_set_pos(infoLabel_, 329, 217);
    lv_obj_set_style_text_letter_space(infoLabel_, -1, LV_PART_MAIN);
    lv_label_set_text(infoLabel_, dateText);
    setHand(hourHand_, localTime->tm_hour % 12 + localTime->tm_min / 60.0 +
                         localTime->tm_sec / 3600.0, 12.0);
    setHand(minuteHand_, localTime->tm_min + localTime->tm_sec / 60.0, 60.0);
    setHand(utcNeedle_, utcTime->tm_hour + utcTime->tm_min / 60.0 +
                        utcTime->tm_sec / 3600.0, 24.0);
    setHand(secondsNeedle_, localTime->tm_sec, 60.0);
    for (lv_obj_t* hand : hands) {
        lv_obj_remove_flag(hand, LV_OBJ_FLAG_HIDDEN);
    }
    return ESP_OK;
}
