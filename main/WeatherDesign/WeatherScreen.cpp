// #############################################################################
// ##                                                                         ##
// ## WeatherScreen.cpp                        (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "WeatherScreen.hpp"

#include <cstddef>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <initializer_list>

#include "WeatherArtwork.hpp"
#include "esp_timer.h"
#include "src/misc/cache/instance/lv_image_cache.h"

extern "C" const uint8_t _binary_weather_background_1_fallback_i8_bin_start[];
extern "C" const uint8_t _binary_weather_background_3_fallback_i8_bin_start[];

namespace {
constexpr int SCREEN_SIZE = 480;
constexpr std::time_t MAX_OBSERVATION_AGE = 3 * 60 * 60;
constexpr const char* DAYS[] = {
    "Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"
};
constexpr const char* MONTHS[] = {
    "Januar", "Februar", "Maerz", "April", "Mai", "Juni",
    "Juli", "August", "September", "Oktober", "November", "Dezember"
};

lv_image_dsc_t backgroundDescriptor(const uint8_t* pixels)
{
    return {
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .flags = 0,
            .w = SCREEN_SIZE, .h = SCREEN_SIZE, .stride = SCREEN_SIZE * 2, .reserved_2 = 0,
        },
        .data_size = SCREEN_SIZE * SCREEN_SIZE * 2,
        .data = pixels, .reserved = nullptr, .reserved_2 = nullptr,
    };
}
lv_image_dsc_t fallbackDescriptor(const uint8_t* pixels)
{
    return {
        .header = {
            .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_I8, .flags = 0,
            .w = SCREEN_SIZE, .h = SCREEN_SIZE, .stride = SCREEN_SIZE, .reserved_2 = 0,
        },
        .data_size = 256 * 4 + SCREEN_SIZE * SCREEN_SIZE,
        .data = pixels, .reserved = nullptr, .reserved_2 = nullptr,
    };
}
const lv_image_dsc_t FALLBACK_BACKGROUNDS[] = {
    fallbackDescriptor(_binary_weather_background_1_fallback_i8_bin_start),
    fallbackDescriptor(_binary_weather_background_3_fallback_i8_bin_start),
};
lv_obj_t* makeLabel(lv_obj_t* parent)
{
    lv_obj_t* label = lv_label_create(parent);
    if (label != nullptr) {
        lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_CLIP);
        lv_obj_add_flag(label, LV_OBJ_FLAG_GESTURE_BUBBLE);
        lv_obj_set_style_text_color(label, lv_color_hex(0xf4f8ff), LV_PART_MAIN);
    }
    return label;
}

void layoutLabel(lv_obj_t* label, int x, int y, int width, int height,
                 const lv_font_t* font, lv_text_align_t align = LV_TEXT_ALIGN_LEFT)
{
    lv_obj_set_pos(label, x, y);
    lv_obj_set_size(label, width, height);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_align(label, align, LV_PART_MAIN);
}

void formatValue(char* buffer, std::size_t size, const WeatherValue& value, const char* suffix)
{
    if (!value.available) {
        std::snprintf(buffer, size, "--");
    } else {
        std::snprintf(buffer, size, "%.0f%s", static_cast<double>(value.value), suffix);
    }
}
}

esp_err_t WeatherScreen::create(lv_obj_t* parent, WeatherArtwork& artwork)
{
    if (parent == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    artwork_ = &artwork;
    background_ = lv_image_create(parent);
    if (background_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_obj_remove_style_all(background_);
    lv_obj_add_flag(background_, LV_OBJ_FLAG_GESTURE_BUBBLE);
    time_ = makeLabel(parent);
    date_ = makeLabel(parent);
    outdoor_ = makeLabel(parent);
    conditions_ = makeLabel(parent);
    source_ = makeLabel(parent);
    dewTitle_ = makeLabel(parent);
    dew_ = makeLabel(parent);
    humidity_ = makeLabel(parent);
    wind_ = makeLabel(parent);
    for (lv_obj_t*& room : rooms_) {
        room = makeLabel(parent);
    }
    for (lv_obj_t* label : {time_, date_, outdoor_, conditions_, source_, dewTitle_,
                            dew_, humidity_, wind_}) {
        if (label == nullptr) {
            return ESP_ERR_NO_MEM;
        }
    }
    for (lv_obj_t* room : rooms_) {
        if (room == nullptr) {
            return ESP_ERR_NO_MEM;
        }
    }
    lv_label_set_text(dewTitle_, "Taupunkt");
    applyLayout();
    return update(nullptr, "SYNCING NTP", WeatherData{}, IndoorData{});
}

void WeatherScreen::applyLayout()
{
    applyBackground();
    lv_obj_set_pos(background_, 0, 0);
    if (design_ == 0) {
        layoutLabel(time_, 26, 47, 186, 65, &lv_font_montserrat_48);
        layoutLabel(date_, 28, 121, 205, 24, &lv_font_montserrat_14);
        layoutLabel(outdoor_, 388, 63, 76, 48, &lv_font_montserrat_32, LV_TEXT_ALIGN_RIGHT);
        layoutLabel(conditions_, 340, 116, 128, 20, &lv_font_montserrat_14, LV_TEXT_ALIGN_RIGHT);
        layoutLabel(source_, 352, 141, 112, 20, &lv_font_montserrat_14, LV_TEXT_ALIGN_RIGHT);
        layoutLabel(dewTitle_, 64, 187, 80, 20, &lv_font_montserrat_14);
        layoutLabel(dew_, 64, 209, 80, 32, &lv_font_montserrat_24);
        layoutLabel(humidity_, 206, 209, 90, 32, &lv_font_montserrat_24);
        layoutLabel(wind_, 369, 209, 99, 32, &lv_font_montserrat_16);
        for (std::size_t i = 0; i < IndoorData::ROOM_COUNT; ++i) {
            layoutLabel(rooms_[i], 20 + static_cast<int>(i) * 151, 396, 140, 32,
                        &lv_font_montserrat_24,
                        LV_TEXT_ALIGN_CENTER);
        }
    } else {
        layoutLabel(time_, 23, 60, 190, 65, &lv_font_montserrat_48);
        layoutLabel(date_, 24, 126, 206, 24, &lv_font_montserrat_14);
        layoutLabel(outdoor_, 24, 167, 130, 65, &lv_font_montserrat_48);
        layoutLabel(conditions_, 24, 242, 180, 22, &lv_font_montserrat_16);
        layoutLabel(source_, 24, 274, 180, 20, &lv_font_montserrat_14);
        layoutLabel(dewTitle_, 58, 310, 93, 18, &lv_font_montserrat_14);
        layoutLabel(dew_, 58, 329, 90, 30, &lv_font_montserrat_24);
        layoutLabel(humidity_, 206, 329, 95, 30, &lv_font_montserrat_24);
        layoutLabel(wind_, 350, 329, 110, 30, &lv_font_montserrat_16);
        for (std::size_t i = 0; i < IndoorData::ROOM_COUNT; ++i) {
            layoutLabel(rooms_[i], 75 + static_cast<int>(i) * 153, 414, 95, 30,
                        &lv_font_montserrat_24);
        }
    }
}

void WeatherScreen::applyBackground()
{
    const int64_t now = esp_timer_get_time();
    for (unsigned design = 0; design < WEATHER_DESIGN_COUNT; ++design) {
        const int scene = weatherSceneKey(design, condition_, daylight_);
        if (scene != requestedScene_[design]) {
            requestedScene_[design] = scene;
            requestedAt_[design] = now;
            artwork_->request(design, scene);
        }
        uint8_t* pixels = scene >= 0 ? artwork_->take(design, scene) : nullptr;
        if (pixels != nullptr) {
            if (artworkPixels_[design] != nullptr) {
                if (lv_image_get_src(background_) == &artworkDescriptor_[design]) {
                    lv_image_set_src(background_, &FALLBACK_BACKGROUNDS[design]);
                }
                lv_image_cache_drop(&artworkDescriptor_[design]);
                std::free(artworkPixels_[design]);
            }
            artworkPixels_[design] = pixels;
            displayedScene_[design] = scene;
            artworkDescriptor_[design] = backgroundDescriptor(pixels);
        } else if (artworkPixels_[design] != nullptr &&
                   !keepWeatherArtwork(displayedScene_[design], design, scene, design,
                                       requestedAt_[design], now)) {
            if (lv_image_get_src(background_) == &artworkDescriptor_[design]) {
                lv_image_set_src(background_, &FALLBACK_BACKGROUNDS[design]);
            }
            lv_image_cache_drop(&artworkDescriptor_[design]);
            std::free(artworkPixels_[design]);
            artworkPixels_[design] = nullptr;
            displayedScene_[design] = -1;
        }
    }
    const void* wanted = artworkPixels_[design_] != nullptr
                             ? static_cast<const void*>(&artworkDescriptor_[design_])
                             : static_cast<const void*>(&FALLBACK_BACKGROUNDS[design_]);
    if (lv_image_get_src(background_) != wanted) {
        lv_image_set_src(background_, wanted);
    }
}

void WeatherScreen::nextDesign()
{
    design_ = (design_ + 1) % WEATHER_DESIGN_COUNT;
    applyLayout();
}

esp_err_t WeatherScreen::update(const std::tm* localTime, const char* status,
                                const WeatherData& weather, const IndoorData& indoor)
{
    if (time_ == nullptr || status == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    char text[64] = {};
    if (localTime == nullptr) {
        lv_label_set_text(time_, "--:--");
        lv_label_set_text(date_, status);
    } else {
        if (localTime->tm_wday < 0 || localTime->tm_wday >= 7 ||
            localTime->tm_mon < 0 || localTime->tm_mon >= 12) {
            return ESP_ERR_INVALID_ARG;
        }
        std::snprintf(text, sizeof(text), "%02d:%02d", localTime->tm_hour, localTime->tm_min);
        lv_label_set_text(time_, text);
        std::snprintf(text, sizeof(text), "%s, %d. %s", DAYS[localTime->tm_wday],
                      localTime->tm_mday, MONTHS[localTime->tm_mon]);
        lv_label_set_text(date_, text);
    }

    const std::time_t now = std::time(nullptr);
    const bool fresh = localTime != nullptr && weather.observedAt > 0 &&
                       weather.observedAt <= now + 300 && now - weather.observedAt <= MAX_OBSERVATION_AGE;
    WeatherValue temperature = fresh ? weather.temperature : WeatherValue{};
    WeatherValue cloud = fresh ? weather.cloudCover : WeatherValue{};
    condition_ = fresh ? weatherCondition(weather) : WeatherCondition::unavailable;
    const uint32_t accent = !temperature.available || temperature.value < 13 ? 0x40b8ff
                            : temperature.value <= 24 ? 0x62db90 : 0xffaa56;
    for (lv_obj_t* label : {outdoor_, dew_, humidity_, wind_}) {
        lv_obj_set_style_text_color(label, lv_color_hex(accent), LV_PART_MAIN);
    }
    formatValue(text, sizeof(text), temperature, "°");
    lv_label_set_text(outdoor_, text);
    const bool precipitationMeasured = fresh && weather.precipitation.available;
    const bool precipitation = precipitationMeasured && weather.precipitation.value > 0;
    const bool namedCondition = condition_ == WeatherCondition::fog ||
                                condition_ == WeatherCondition::rain ||
                                condition_ == WeatherCondition::showers ||
                                condition_ == WeatherCondition::snow ||
                                condition_ == WeatherCondition::thunderstorm ||
                                condition_ == WeatherCondition::hail;
    const bool precipitationCondition = condition_ == WeatherCondition::rain ||
                                        condition_ == WeatherCondition::showers ||
                                        condition_ == WeatherCondition::snow ||
                                        condition_ == WeatherCondition::thunderstorm ||
                                        condition_ == WeatherCondition::hail;
    if (namedCondition && precipitationCondition && precipitationMeasured) {
        std::snprintf(text, sizeof(text), "%s 1h: %.1f mm",
                      weatherConditionLabel(condition_),
                      static_cast<double>(weather.precipitation.value));
        lv_label_set_text(conditions_, text);
    } else if (namedCondition) {
        lv_label_set_text(conditions_, weatherConditionLabel(condition_));
    } else if (precipitation) {
        std::snprintf(text, sizeof(text), "1h: %.1f mm",
                      static_cast<double>(weather.precipitation.value));
        lv_label_set_text(conditions_, text);
    } else if (cloud.available) {
        std::snprintf(text, sizeof(text), "Wolken %.0f%%", static_cast<double>(cloud.value));
        lv_label_set_text(conditions_, text);
    } else {
        lv_label_set_text(conditions_, weatherConditionLabel(condition_));
    }
    if (fresh) {
        std::tm utc = {};
        if (gmtime_r(&now, &utc) == nullptr) {
            return ESP_FAIL;
        }
        daylight_ = isDaylight(utc);
    }
    applyBackground();
    if (fresh) {
        std::tm observed = {};
        if (localtime_r(&weather.observedAt, &observed) == nullptr) {
            return ESP_FAIL;
        }
        std::snprintf(text, sizeof(text), "DWD %02d:%02d", observed.tm_hour, observed.tm_min);
        lv_label_set_text(source_, text);
    } else {
        lv_label_set_text(source_, "DWD: --");
    }
    formatValue(text, sizeof(text), fresh ? weather.dewPoint : WeatherValue{}, "°");
    lv_label_set_text(dew_, text);
    formatValue(text, sizeof(text), fresh ? weather.humidity : WeatherValue{}, "%");
    lv_label_set_text(humidity_, text);
    formatValue(text, sizeof(text), fresh ? weather.wind : WeatherValue{}, " km/h");
    lv_label_set_text(wind_, text);
    for (std::size_t i = 0; i < IndoorData::ROOM_COUNT; ++i) {
        if (indoor.rooms[i].available) {
            std::snprintf(text, sizeof(text), "%.1f°", static_cast<double>(indoor.rooms[i].value));
            lv_label_set_text(rooms_[i], text);
        } else {
            lv_label_set_text(rooms_[i], "--");
        }
    }
    return ESP_OK;
}
