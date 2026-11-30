// #############################################################################
// ##                                                                         ##
// ## LocomotiveClockDesignV1.cpp              (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "LocomotiveClockDesignV1.hpp"

#include <cmath>

extern "C" const uint8_t _binary_locomotive_clock_v1_background_i8_bin_start[];

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr int32_t SCREEN_SIZE = 480;
constexpr int32_t MAIN_CENTER_X = 240;
constexpr int32_t MAIN_CENTER_Y = 164;
constexpr int32_t MAIN_HAND_LAYER_SIZE = 224;
constexpr int32_t MAIN_HAND_CENTER = MAIN_HAND_LAYER_SIZE / 2;
constexpr int32_t AUX_DIAL_SIZE = 88;
constexpr int32_t AUX_DIAL_CENTER = AUX_DIAL_SIZE / 2;
constexpr int32_t AUX_DIAL_Y = 323;
constexpr int32_t AUX_LEFT_X = 96;
constexpr int32_t AUX_RIGHT_X = 384;
constexpr uint32_t CLOCK_BACKGROUND_DATA_SIZE = 256 * 4 + SCREEN_SIZE * SCREEN_SIZE;

const lv_image_dsc_t CLOCK_BACKGROUND = {
    .header = {
        .magic = LV_IMAGE_HEADER_MAGIC,
        .cf = LV_COLOR_FORMAT_I8,
        .flags = 0,
        .w = SCREEN_SIZE,
        .h = SCREEN_SIZE,
        .stride = SCREEN_SIZE,
        .reserved_2 = 0,
    },
    .data_size = CLOCK_BACKGROUND_DATA_SIZE,
    .data = _binary_locomotive_clock_v1_background_i8_bin_start,
    .reserved = nullptr,
    .reserved_2 = nullptr,
};

lv_obj_t* createCircleAt(lv_obj_t* parent, int32_t centerX, int32_t centerY,
                         int32_t size, uint32_t background, uint32_t border,
                         int32_t borderWidth)
{
    lv_obj_t* circle = lv_obj_create(parent);
    if (circle == nullptr) {
        return nullptr;
    }

    lv_obj_remove_style_all(circle);
    lv_obj_set_size(circle, size, size);
    lv_obj_set_pos(circle, centerX - size / 2, centerY - size / 2);
    lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(circle, lv_color_hex(background), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(circle, lv_color_hex(border), LV_PART_MAIN);
    lv_obj_set_style_border_width(circle, borderWidth, LV_PART_MAIN);
    lv_obj_add_flag(circle, LV_OBJ_FLAG_GESTURE_BUBBLE);
    return circle;
}

void setMetalGradient(lv_obj_t* object, uint32_t highlight, uint32_t shadow)
{
    lv_obj_set_style_bg_grad_color(object, lv_color_hex(shadow), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(object, LV_GRAD_DIR_VER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(object, lv_color_hex(highlight), LV_PART_MAIN);
}

lv_obj_t* createHandLayer(lv_obj_t* parent, int32_t centerX, int32_t centerY,
                          int32_t size)
{
    lv_obj_t* layer = lv_obj_create(parent);
    if (layer == nullptr) {
        return nullptr;
    }

    lv_obj_remove_style_all(layer);
    lv_obj_set_size(layer, size, size);
    lv_obj_set_pos(layer, centerX - size / 2, centerY - size / 2);
    lv_obj_set_style_bg_opa(layer, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_add_flag(layer, LV_OBJ_FLAG_GESTURE_BUBBLE);
    return layer;
}

lv_obj_t* createScale(lv_obj_t* parent, int32_t centerX, int32_t centerY,
                      int32_t size, int32_t rangeMaximum, uint32_t tickCount,
                      uint32_t majorEvery, const char* labels[])
{
    lv_obj_t* scale = lv_scale_create(parent);
    if (scale == nullptr) {
        return nullptr;
    }

    lv_obj_set_size(scale, size, size);
    lv_obj_set_pos(scale, centerX - size / 2, centerY - size / 2);
    lv_obj_set_style_bg_opa(scale, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(scale, 0, LV_PART_MAIN);
    lv_obj_set_style_arc_width(scale, 0, LV_PART_MAIN);
    lv_obj_add_flag(scale, LV_OBJ_FLAG_GESTURE_BUBBLE);

    lv_scale_set_mode(scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_total_tick_count(scale, tickCount);
    lv_scale_set_major_tick_every(scale, majorEvery);
    lv_scale_set_range(scale, 0, rangeMaximum);
    lv_scale_set_angle_range(scale, 360);
    lv_scale_set_rotation(scale, 270);
    lv_scale_set_label_show(scale, labels != nullptr);
    if (labels != nullptr) {
        lv_scale_set_text_src(scale, labels);
        lv_obj_set_style_text_color(scale, lv_color_hex(0x39291D), LV_PART_INDICATOR);
        lv_obj_set_style_text_font(scale, &lv_font_montserrat_16, LV_PART_INDICATOR);
    }

    lv_obj_set_style_line_color(scale, lv_color_hex(0x5A422B), LV_PART_ITEMS);
    lv_obj_set_style_length(scale, 3, LV_PART_ITEMS);
    lv_obj_set_style_line_width(scale, 1, LV_PART_ITEMS);
    lv_obj_set_style_line_color(scale, lv_color_hex(0x36271B), LV_PART_INDICATOR);
    lv_obj_set_style_length(scale, 7, LV_PART_INDICATOR);
    lv_obj_set_style_line_width(scale, 2, LV_PART_INDICATOR);

    return scale;
}

esp_err_t createDateLabel(lv_obj_t* parent, lv_obj_t** labelOut)
{
    lv_obj_t* label = lv_label_create(parent);
    if (label == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    lv_label_set_text(label, "Starting clock...");
    lv_obj_set_size(label, 114, 36);
    lv_obj_set_pos(label, 183, 332);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(0xC08A43), LV_PART_MAIN);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_add_flag(label, LV_OBJ_FLAG_GESTURE_BUBBLE);
    *labelOut = label;
    return ESP_OK;
}
}

esp_err_t LocomotiveClockDesignV1::create(lv_obj_t* parent)
{
    if (parent == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    lv_obj_t* background = lv_image_create(parent);
    if (background == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_obj_remove_style_all(background);
    lv_image_set_src(background, &CLOCK_BACKGROUND);
    lv_obj_set_pos(background, 0, 0);
    lv_obj_add_flag(background, LV_OBJ_FLAG_GESTURE_BUBBLE);

    mainHandLayer_ = createHandLayer(parent, MAIN_CENTER_X, MAIN_CENTER_Y,
                                     MAIN_HAND_LAYER_SIZE);
    if (mainHandLayer_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    esp_err_t error = createHand(mainHandLayer_, hourHand_, 0x29231A, 0x282A2A,
                                 0xE0B56A, 8, 5, 2);
    if (error != ESP_OK) {
        return error;
    }
    error = createHand(mainHandLayer_, minuteHand_, 0x29231A, 0x282A2A,
                       0xD6AC64, 6, 4, 2);
    if (error != ESP_OK) {
        return error;
    }

    static const char* secondsLabels[] = {"", "15", "30", "45", "", nullptr};
    static const char* dayLabels[] = {"", "6", "12", "18", "", nullptr};
    secondsDial_ = createScale(parent, AUX_LEFT_X, AUX_DIAL_Y, AUX_DIAL_SIZE,
                               60, 61, 15, secondsLabels);
    dayDial_ = createScale(parent, AUX_RIGHT_X, AUX_DIAL_Y, AUX_DIAL_SIZE,
                           24, 25, 6, dayLabels);
    if (secondsDial_ == nullptr || dayDial_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    error = createHand(secondsDial_, secondsHand_, 0x2A2118, 0x8B3E29,
                       0xD7AD65, 5, 3, 1);
    if (error != ESP_OK) {
        return error;
    }
    error = createHand(dayDial_, dayHand_, 0x2A2118, 0x72502C,
                       0xE0BA72, 5, 3, 1);
    if (error != ESP_OK) {
        return error;
    }

    lv_obj_t* mainHub = createCircleAt(parent, MAIN_CENTER_X, MAIN_CENTER_Y,
                                       18, 0xB98945, 0x5A3D1F, 2);
    lv_obj_t* secondsHub = createCircleAt(parent, AUX_LEFT_X, AUX_DIAL_Y,
                                          12, 0xA97B3D, 0x4F351E, 1);
    lv_obj_t* dayHub = createCircleAt(parent, AUX_RIGHT_X, AUX_DIAL_Y,
                                      12, 0xA97B3D, 0x4F351E, 1);
    if (mainHub == nullptr || secondsHub == nullptr || dayHub == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    setMetalGradient(mainHub, 0xE1BD77, 0x79502A);
    setMetalGradient(secondsHub, 0xD0A45D, 0x6B4828);
    setMetalGradient(dayHub, 0xD0A45D, 0x6B4828);

    error = createDateLabel(parent, &infoLabel_);
    if (error != ESP_OK) {
        return error;
    }

    setHands(nullptr);
    return ESP_OK;
}

esp_err_t LocomotiveClockDesignV1::createHand(lv_obj_t* parent, HandLayers& hand,
                                  uint32_t shadowColor, uint32_t metalColor,
                                  uint32_t highlightColor, int32_t shadowWidth,
                                  int32_t metalWidth, int32_t highlightWidth)
{
    auto createLayer = [parent](uint32_t color, int32_t width) -> lv_obj_t* {
        lv_obj_t* line = lv_line_create(parent);
        if (line == nullptr) {
            return nullptr;
        }

        lv_obj_set_style_line_color(line, lv_color_hex(color), LV_PART_MAIN);
        lv_obj_set_style_line_width(line, width, LV_PART_MAIN);
        lv_obj_set_style_line_rounded(line, true, LV_PART_MAIN);
        lv_obj_add_flag(line, LV_OBJ_FLAG_GESTURE_BUBBLE);
        return line;
    };

    hand.shadow = createLayer(shadowColor, shadowWidth);
    hand.metal = createLayer(metalColor, metalWidth);
    hand.highlight = createLayer(highlightColor, highlightWidth);
    if (hand.shadow == nullptr || hand.metal == nullptr || hand.highlight == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

esp_err_t LocomotiveClockDesignV1::update(const std::tm* localTime, const char* status,
                              const char* date)
{
    if (mainHandLayer_ == nullptr || secondsDial_ == nullptr || dayDial_ == nullptr ||
        infoLabel_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    if (status == nullptr || date == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    setHands(localTime);
    lv_label_set_text(infoLabel_, localTime == nullptr ? status : date);
    return ESP_OK;
}

void LocomotiveClockDesignV1::setHands(const std::tm* localTime)
{
    if (localTime == nullptr) {
        setHand(hourHand_, 0.0, 12.0, 63, MAIN_HAND_CENTER);
        setHand(minuteHand_, 0.0, 60.0, 91, MAIN_HAND_CENTER);
        setHand(secondsHand_, 0.0, 60.0, 29, AUX_DIAL_CENTER);
        setHand(dayHand_, 0.0, 24.0, 29, AUX_DIAL_CENTER);
        return;
    }

    const double hourOfDay = localTime->tm_hour % 12 +
                             localTime->tm_min / 60.0 +
                             localTime->tm_sec / 3600.0;
    const double minuteOfHour = localTime->tm_min + localTime->tm_sec / 60.0;
    const double dayHour = localTime->tm_hour +
                           localTime->tm_min / 60.0 +
                           localTime->tm_sec / 3600.0;

    setHand(hourHand_, hourOfDay, 12.0, 63, MAIN_HAND_CENTER);
    setHand(minuteHand_, minuteOfHour, 60.0, 91, MAIN_HAND_CENTER);
    setHand(secondsHand_, localTime->tm_sec, 60.0, 29, AUX_DIAL_CENTER);
    setHand(dayHand_, dayHour, 24.0, 29, AUX_DIAL_CENTER);
}

void LocomotiveClockDesignV1::setHand(HandLayers& hand, double value, double units,
                          int32_t length, int32_t center)
{
    const double angle = (value / units) * 2.0 * PI - PI / 2.0;
    hand.points[0].x = static_cast<lv_value_precise_t>(center);
    hand.points[0].y = static_cast<lv_value_precise_t>(center);
    hand.points[1].x = static_cast<lv_value_precise_t>(
        center + std::lround(std::cos(angle) * length));
    hand.points[1].y = static_cast<lv_value_precise_t>(
        center + std::lround(std::sin(angle) * length));

    lv_line_set_points_mutable(hand.shadow, hand.points, 2);
    lv_line_set_points_mutable(hand.metal, hand.points, 2);
    lv_line_set_points_mutable(hand.highlight, hand.points, 2);
}
