// #############################################################################
// ##                                                                         ##
// ## LocomotiveClockDesignV2.cpp              (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "LocomotiveClockDesignV2.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>

#include "widgets/line/lv_line.h"

extern "C" const uint8_t _binary_locomotive_clock_v2_background_i8_bin_start[];

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr int32_t SCREEN_SIZE = 480;
constexpr int32_t MAIN_CENTER_X = 240;
constexpr int32_t MAIN_CENTER_Y = 175;
constexpr int32_t MAIN_HAND_LAYER_SIZE = 224;
constexpr int32_t MAIN_HAND_CENTER = MAIN_HAND_LAYER_SIZE / 2;
constexpr int32_t AUX_DIAL_SIZE = 88;
constexpr int32_t AUX_DIAL_CENTER = AUX_DIAL_SIZE / 2;
constexpr int32_t AUX_DIAL_Y = 328;
constexpr int32_t AUX_LEFT_X = 96;
constexpr int32_t AUX_RIGHT_X = 384;
constexpr uint32_t CLOCK_BACKGROUND_DATA_SIZE = 256 * 4 + SCREEN_SIZE * SCREEN_SIZE;
constexpr const char* MONTH_ABBREVIATIONS[] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC",
};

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
    .data = _binary_locomotive_clock_v2_background_i8_bin_start,
    .reserved = nullptr,
    .reserved_2 = nullptr,
};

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
    lv_obj_set_pos(label, 183, 340);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(0xC08A43), LV_PART_MAIN);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_add_flag(label, LV_OBJ_FLAG_GESTURE_BUBBLE);
    *labelOut = label;
    return ESP_OK;
}
}

esp_err_t LocomotiveClockDesignV2::create(lv_obj_t* parent)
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

    esp_err_t error = createHand(mainHandLayer_, hourHand_, HandStyle::hour,
                                 65, MAIN_HAND_CENTER, 6);
    if (error != ESP_OK) {
        return error;
    }
    error = createHand(mainHandLayer_, minuteHand_, HandStyle::minute,
                       82, MAIN_HAND_CENTER, 5);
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

    error = createHand(secondsDial_, secondsHand_, HandStyle::seconds,
                       29, AUX_DIAL_CENTER, 2);
    if (error != ESP_OK) {
        return error;
    }
    error = createHand(dayDial_, dayHand_, HandStyle::day,
                       29, AUX_DIAL_CENTER, 2);
    if (error != ESP_OK) {
        return error;
    }

    error = createDateLabel(parent, &infoLabel_);
    if (error != ESP_OK) {
        return error;
    }

    setHands(nullptr);
    return ESP_OK;
}

esp_err_t LocomotiveClockDesignV2::createHand(lv_obj_t* parent, HandLayers& hand,
                                              HandStyle style, int32_t length,
                                              int32_t center, int32_t width)
{
    hand.style = style;
    hand.length = length;
    hand.center = center;
    hand.width = width;

    uint32_t outlineColor;
    uint32_t metalColor;
    uint32_t spineColor;
    uint32_t glintColor;
    int32_t outlineWidth;
    int32_t metalWidth;
    int32_t spineWidth;
    int32_t headFillWidth;
    switch (style) {
    case HandStyle::hour:
        outlineColor = 0x4A3019;
        metalColor = 0x936927;
        spineColor = 0xB18640;
        glintColor = 0xC49A56;
        outlineWidth = 3;
        metalWidth = 2;
        spineWidth = 1;
        headFillWidth = 4;
        break;
    case HandStyle::minute:
        outlineColor = 0x3D2B18;
        metalColor = 0x9C7130;
        spineColor = 0xB88E49;
        glintColor = 0xC9A15F;
        outlineWidth = 3;
        metalWidth = 1;
        spineWidth = 1;
        headFillWidth = 2;
        break;
    case HandStyle::seconds:
        outlineColor = 0x302116;
        metalColor = 0x624528;
        spineColor = 0xD0A45D;
        glintColor = 0xEED08F;
        outlineWidth = 3;
        metalWidth = 1;
        spineWidth = 1;
        headFillWidth = 1;
        break;
    case HandStyle::day:
        outlineColor = 0x35200E;
        metalColor = 0x73532D;
        spineColor = 0xD9B56F;
        glintColor = 0xF5DEA9;
        outlineWidth = 3;
        metalWidth = 1;
        spineWidth = 1;
        headFillWidth = 1;
        break;
    default:
        return ESP_ERR_INVALID_ARG;
    }

    auto createLayer = [parent](uint32_t color, int32_t lineWidth) -> lv_obj_t* {
        lv_obj_t* line = lv_line_create(parent);
        if (line == nullptr) {
            return nullptr;
        }
        lv_obj_set_style_line_color(line, lv_color_hex(color), LV_PART_MAIN);
        lv_obj_set_style_line_width(line, lineWidth, LV_PART_MAIN);
        lv_obj_set_style_line_rounded(line, true, LV_PART_MAIN);
        lv_obj_add_flag(line, LV_OBJ_FLAG_GESTURE_BUBBLE);
        return line;
    };

    const bool isMainHand = style == HandStyle::hour || style == HandStyle::minute;
    if (isMainHand) {
        hand.metal = createLayer(metalColor, 2);
        hand.outline = createLayer(outlineColor, 1);
    } else {
        hand.outline = createLayer(outlineColor, outlineWidth);
        hand.metal = createLayer(metalColor, metalWidth);
    }
    hand.spine = createLayer(spineColor, spineWidth);
    hand.glint = createLayer(glintColor, 1);
    if (!isMainHand) {
        hand.headOutline = createLayer(outlineColor, 1);
        hand.headMetal = createLayer(metalColor, headFillWidth);
    }
    if (hand.outline == nullptr || hand.metal == nullptr ||
        hand.spine == nullptr || hand.glint == nullptr ||
        (!isMainHand &&
         (hand.headOutline == nullptr || hand.headMetal == nullptr))) {
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}

esp_err_t LocomotiveClockDesignV2::update(const std::tm* localTime, const std::tm* utcTime,
                                         const char* status, const char* date)
{
    (void)utcTime;
    if (mainHandLayer_ == nullptr || secondsDial_ == nullptr || dayDial_ == nullptr ||
        infoLabel_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    if (status == nullptr || date == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    const char* displayText = status;
    char formattedDate[7] = {};
    if (localTime != nullptr) {
        if (localTime->tm_mon < 0 || localTime->tm_mon >= 12 ||
            localTime->tm_mday < 1 || localTime->tm_mday > 31) {
            return ESP_ERR_INVALID_ARG;
        }

        const int formattedLength = std::snprintf(
            formattedDate, sizeof(formattedDate), "%s %02d",
            MONTH_ABBREVIATIONS[localTime->tm_mon], localTime->tm_mday);
        if (formattedLength < 0 ||
            static_cast<std::size_t>(formattedLength) >= sizeof(formattedDate)) {
            return ESP_ERR_INVALID_SIZE;
        }
        displayText = formattedDate;
    }

    setHands(localTime);
    lv_label_set_text(infoLabel_, displayText);
    return ESP_OK;
}

void LocomotiveClockDesignV2::setHands(const std::tm* localTime)
{
    if (localTime == nullptr) {
        setHand(hourHand_, 0.0, 12.0, &hourPoints_);
        setHand(minuteHand_, 0.0, 60.0, &minutePoints_);
        setHand(secondsHand_, 0.0, 60.0, nullptr);
        setHand(dayHand_, 0.0, 24.0, nullptr);
        return;
    }

    const double hourOfDay = localTime->tm_hour % 12 +
                             localTime->tm_min / 60.0 +
                             localTime->tm_sec / 3600.0;
    const double minuteOfHour = localTime->tm_min + localTime->tm_sec / 60.0;
    const double dayHour = localTime->tm_hour +
                           localTime->tm_min / 60.0 +
                           localTime->tm_sec / 3600.0;

    setHand(hourHand_, hourOfDay, 12.0, &hourPoints_);
    setHand(minuteHand_, minuteOfHour, 60.0, &minutePoints_);
    setHand(secondsHand_, localTime->tm_sec, 60.0, nullptr);
    setHand(dayHand_, dayHour, 24.0, nullptr);
}

void LocomotiveClockDesignV2::setHand(HandLayers& hand, double value, double units,
                                     MainHandPoints* mainPoints)
{
    hand.angle = (value / units) * 2.0 * PI - PI / 2.0;
    const double directionX = std::cos(hand.angle);
    const double directionY = std::sin(hand.angle);
    const double perpendicularX = -directionY;
    const double perpendicularY = directionX;
    const bool isMainHand = mainPoints != nullptr;
    const double pivotInset = isMainHand ? 10.0 : 6.0;

    const auto setPoint = [&hand, directionX, directionY, perpendicularX,
                           perpendicularY](lv_point_precise_t& point,
                                           double along, double across) {
        point.x = static_cast<lv_value_precise_t>(
            hand.center + std::lround(directionX * along + perpendicularX * across));
        point.y = static_cast<lv_value_precise_t>(
            hand.center + std::lround(directionY * along + perpendicularY * across));
    };

    if (isMainHand) {
        constexpr std::size_t PROFILE_POINT_COUNT = 15;
        constexpr std::size_t FILL_STEP_COUNT = 48;
        static constexpr double HOUR_PROFILE_ALONG[PROFILE_POINT_COUNT] = {
            0.0, 0.12, 0.25, 0.35, 0.40, 0.45, 0.51, 0.57,
            0.62, 0.67, 0.72, 0.76, 0.85, 0.96, 1.0,
        };
        static constexpr double HOUR_PROFILE_WIDTH[PROFILE_POINT_COUNT] = {
            0.12, 0.12, 0.13, 0.15, 0.22, 0.42, 0.67, 0.80,
            0.76, 0.50, 0.23, 0.12, 0.10, 0.06, 0.0,
        };
        static constexpr double MINUTE_PROFILE_ALONG[PROFILE_POINT_COUNT] = {
            0.0, 0.12, 0.24, 0.32, 0.40, 0.48, 0.56, 0.62,
            0.68, 0.74, 0.79, 0.86, 0.93, 0.98, 1.0,
        };
        static constexpr double MINUTE_PROFILE_WIDTH[PROFILE_POINT_COUNT] = {
            0.13, 0.13, 0.15, 0.23, 0.38, 0.53, 0.59, 0.55,
            0.43, 0.27, 0.15, 0.11, 0.09, 0.06, 0.0,
        };

        const double* profileAlong = hand.style == HandStyle::hour
                                        ? HOUR_PROFILE_ALONG
                                        : MINUTE_PROFILE_ALONG;
        const double* profileWidth = hand.style == HandStyle::hour
                                         ? HOUR_PROFILE_WIDTH
                                         : MINUTE_PROFILE_WIDTH;
        const double activeLength = hand.length - pivotInset;
        const auto alongAt = [pivotInset, activeLength](double position) {
            return pivotInset + activeLength * position;
        };
        const auto widthScaleAt = [profileAlong, profileWidth,
                                   PROFILE_POINT_COUNT](double position) {
            for (std::size_t index = 0; index + 1 < PROFILE_POINT_COUNT; ++index) {
                if (position <= profileAlong[index + 1]) {
                    const double range = profileAlong[index + 1] - profileAlong[index];
                    const double fraction = (position - profileAlong[index]) / range;
                    return profileWidth[index] +
                           (profileWidth[index + 1] - profileWidth[index]) * fraction;
                }
            }
            return 0.0;
        };

        for (std::size_t index = 0; index < PROFILE_POINT_COUNT; ++index) {
            const double along = alongAt(profileAlong[index]);
            const double halfWidth = hand.width * profileWidth[index];
            setPoint(mainPoints->outline[index], along, halfWidth);
            setPoint(mainPoints->outline[PROFILE_POINT_COUNT * 2 - 1 - index],
                     along, -halfWidth);
        }

        for (std::size_t index = 0; index < FILL_STEP_COUNT; ++index) {
            const double position = static_cast<double>(index) /
                                    static_cast<double>(FILL_STEP_COUNT - 1);
            const double along = alongAt(position);
            const double halfWidth = hand.width * widthScaleAt(position);
            lv_point_precise_t& first = mainPoints->fill[index * 2];
            lv_point_precise_t& second = mainPoints->fill[index * 2 + 1];
            if (index % 2 == 0) {
                setPoint(first, along, -halfWidth);
                setPoint(second, along, halfWidth);
            } else {
                setPoint(first, along, halfWidth);
                setPoint(second, along, -halfWidth);
            }
        }

        const bool isHourHand = hand.style == HandStyle::hour;
        setPoint(hand.spinePoints[0], alongAt(0.02), 0.0);
        setPoint(hand.spinePoints[1], alongAt(isHourHand ? 0.38 : 0.30), 0.0);
        setPoint(hand.glintPoints[0], alongAt(isHourHand ? 0.45 : 0.34), -0.7);
        setPoint(hand.glintPoints[1], alongAt(isHourHand ? 0.64 : 0.70), -0.7);

        lv_line_set_points_mutable(hand.outline, mainPoints->outline,
                                   PROFILE_POINT_COUNT * 2);
        lv_line_set_points_mutable(hand.metal, mainPoints->fill,
                                   FILL_STEP_COUNT * 2);
        lv_line_set_points_mutable(hand.spine, hand.spinePoints, 2);
        lv_line_set_points_mutable(hand.glint, hand.glintPoints, 2);
        return;
    }

    const double headStart =
        hand.style == HandStyle::seconds ? 0.78 : 0.76;
    const double headWidthScale =
        hand.style == HandStyle::seconds ? 0.75 : 0.85;
    const double headBase = hand.length * headStart;
    const double headLength = hand.length - headBase;
    const double headHalfWidth = std::max(1.0, hand.width * headWidthScale);

    setPoint(hand.outlinePoints[0], pivotInset, 0.0);
    setPoint(hand.outlinePoints[1], hand.length * 0.92, 0.0);
    setPoint(hand.metalPoints[0], pivotInset, 0.0);
    setPoint(hand.metalPoints[1], hand.length * 0.90, 0.0);
    setPoint(hand.spinePoints[0], std::max(pivotInset, hand.length * 0.12), 0.0);
    setPoint(hand.spinePoints[1], hand.length * 0.68, 0.0);
    setPoint(hand.glintPoints[0], std::max(pivotInset, hand.length * 0.18), -0.8);
    setPoint(hand.glintPoints[1], hand.length * 0.54, -0.8);

    const double headAlong[] = {
        0.0, 0.14, 0.42, 0.72, 0.93, 1.0,
        0.93, 0.72, 0.42, 0.14, 0.0,
    };
    const double headAcross[] = {
        0.0, headHalfWidth * 0.38, headHalfWidth * 0.78, headHalfWidth,
        headHalfWidth * 0.62, 0.0, -headHalfWidth * 0.62,
        -headHalfWidth, -headHalfWidth * 0.78,
        -headHalfWidth * 0.38, 0.0,
    };
    for (std::size_t index = 0; index < 11; ++index) {
        setPoint(hand.headOutlinePoints[index],
                 headBase + headLength * headAlong[index], headAcross[index]);
    }
    setPoint(hand.headMetalPoints[0], headBase + headLength * 0.18, 0.0);
    setPoint(hand.headMetalPoints[1], headBase + headLength * 0.82, 0.0);

    lv_line_set_points_mutable(hand.outline, hand.outlinePoints, 2);
    lv_line_set_points_mutable(hand.metal, hand.metalPoints, 2);
    lv_line_set_points_mutable(hand.spine, hand.spinePoints, 2);
    lv_line_set_points_mutable(hand.glint, hand.glintPoints, 2);
    lv_line_set_points_mutable(hand.headOutline, hand.headOutlinePoints, 11);
    lv_line_set_points_mutable(hand.headMetal, hand.headMetalPoints, 2);
}
