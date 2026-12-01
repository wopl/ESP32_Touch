// #############################################################################
// ##                                                                         ##
// ## HomeScreen.cpp                           (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "HomeScreen.hpp"

extern "C" const uint8_t _binary_home_glass_background_rgb565_bin_start[];

namespace {
constexpr int32_t SCREEN_SIZE = 480;
constexpr int TILE_SIZE = 102;
// Tile origins measured from the 480x480 background image.
constexpr int TILE_X[] = {51, 189, 327, 51};
constexpr int TILE_Y[] = {52, 52, 52, 192};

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
