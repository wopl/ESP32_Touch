// #############################################################################
// ##                                                                         ##
// ## HomeScreen.cpp                           (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "HomeScreen.hpp"

extern "C" const uint8_t _binary_home_glass_background_rgb565_bin_start[];
extern "C" const uint8_t _binary_home_clock_hour_argb8888_bin_start[];
extern "C" const uint8_t _binary_home_clock_minute_argb8888_bin_start[];
extern "C" const uint8_t _binary_home_clock_second_argb8888_bin_start[];
extern "C" const uint8_t _binary_home_clock_hub_argb8888_bin_start[];

namespace {
constexpr int32_t SCREEN_SIZE = 480;
constexpr int TILE_SIZE = 102;
constexpr int32_t HAND_SIZE = 90;
constexpr int32_t HAND_PIVOT = 45;
constexpr int32_t CLOCK_X = 196;
constexpr int32_t CLOCK_Y = 59;
constexpr int32_t FULL_ROTATION = 3600;
// Per-sprite centerline calibration: pivot x and axis offset in 0.1-degree units.
constexpr int32_t HAND_PIVOT_X[] = {46, 44, 45};
constexpr int32_t HAND_AXIS_OFFSETS[] = {1, -1, 2};
// LVGL rotation uses tenths of a degree; retain the artwork pose until time is available.
constexpr int32_t INITIAL_ANGLES[] = {3058, 539, 2025};
// Tile origins measured from the 480x480 background image.
constexpr int TILE_X[] = {51, 189, 327, 51};
constexpr int TILE_Y[] = {52, 52, 52, 192};

constexpr int32_t normalizeRotation(int32_t angle)
{
    const int32_t normalized = angle % FULL_ROTATION;
    return normalized < 0 ? normalized + FULL_ROTATION : normalized;
}

void setHandRotation(lv_obj_t* hand, int32_t angle, unsigned index)
{
    lv_image_set_rotation(hand, normalizeRotation(angle - HAND_AXIS_OFFSETS[index]));
}

constexpr lv_image_dsc_t makeClockImage(const uint8_t* data)
{
    return {
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_ARGB8888,
            .flags = 0,
            .w = HAND_SIZE,
            .h = HAND_SIZE,
            .stride = HAND_SIZE * 4,
            .reserved_2 = 0,
        },
        .data_size = HAND_SIZE * HAND_SIZE * 4,
        .data = data,
        .reserved = nullptr,
        .reserved_2 = nullptr,
    };
}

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
    .data = _binary_home_glass_background_rgb565_bin_start,
    .reserved = nullptr,
    .reserved_2 = nullptr,
};

const lv_image_dsc_t HAND_IMAGES[] = {
    makeClockImage(_binary_home_clock_hour_argb8888_bin_start),
    makeClockImage(_binary_home_clock_minute_argb8888_bin_start),
    makeClockImage(_binary_home_clock_second_argb8888_bin_start),
};
const lv_image_dsc_t HUB_IMAGE = makeClockImage(_binary_home_clock_hub_argb8888_bin_start);
}

esp_err_t HomeScreen::create(lv_obj_t* parent, lv_event_cb_t callback, void* userData)
{
    if (parent == nullptr || callback == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    lv_obj_t* background = lv_image_create(parent);
    if (background == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_image_set_src(background, &BACKGROUND);
    lv_obj_set_pos(background, 0, 0);
    lv_obj_remove_flag(background, LV_OBJ_FLAG_CLICKABLE);

    for (unsigned hand = 0; hand < HAND_COUNT; ++hand) {
        lv_obj_t* image = lv_image_create(parent);
        if (image == nullptr) {
            return ESP_ERR_NO_MEM;
        }
        lv_obj_remove_style_all(image);
        lv_image_set_src(image, &HAND_IMAGES[hand]);
        lv_obj_set_pos(image, CLOCK_X + HAND_PIVOT - HAND_PIVOT_X[hand], CLOCK_Y);
        lv_image_set_pivot(image, HAND_PIVOT_X[hand], HAND_PIVOT);
        setHandRotation(image, INITIAL_ANGLES[hand], hand);
        lv_obj_remove_flag(image, LV_OBJ_FLAG_CLICKABLE);
        hands_[hand] = image;
    }

    lv_obj_t* hub = lv_image_create(parent);
    if (hub == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_obj_remove_style_all(hub);
    lv_image_set_src(hub, &HUB_IMAGE);
    lv_obj_set_pos(hub, CLOCK_X, CLOCK_Y);
    lv_obj_remove_flag(hub, LV_OBJ_FLAG_CLICKABLE);

    for (unsigned area = 0; area < AREA_COUNT; ++area) {
        lv_obj_t* hit = lv_obj_create(parent);
        if (hit == nullptr) {
            return ESP_ERR_NO_MEM;
        }
        lv_obj_remove_style_all(hit);
        lv_obj_set_pos(hit, TILE_X[area], TILE_Y[area]);
        lv_obj_set_size(hit, TILE_SIZE, TILE_SIZE + 34);
        lv_obj_add_flag(hit, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_remove_flag(hit, LV_OBJ_FLAG_SCROLLABLE);
        icons_[area] = hit;
        if (lv_obj_add_event_cb(hit, callback, LV_EVENT_CLICKED, userData) == nullptr) {
            return ESP_ERR_NO_MEM;
        }
    }
    return ESP_OK;
}

int HomeScreen::areaFor(const lv_obj_t* object) const
{
    for (unsigned index = 0; index < AREA_COUNT; ++index) {
        if (icons_[index] == object) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

void HomeScreen::updateClock(const std::tm* localTime)
{
    if (localTime == nullptr) {
        return;
    }

    const int32_t seconds = localTime->tm_sec;
    const int32_t minutes = localTime->tm_min;
    const int32_t hours = localTime->tm_hour % 12;

    setHandRotation(hands_[0], hours * 300 + minutes * 5 + (seconds + 6) / 12, 0);
    setHandRotation(hands_[1], minutes * 60 + seconds, 1);
    setHandRotation(hands_[2], seconds * 60, 2);
}
