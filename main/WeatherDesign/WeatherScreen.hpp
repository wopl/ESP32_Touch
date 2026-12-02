// #############################################################################
// ##                                                                         ##
// ## WeatherScreen.hpp                        (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <ctime>

#include "esp_err.h"
#include "lvgl.h"

#include "WeatherData.hpp"
#include "IndoorData.hpp"
#include "WeatherScene.hpp"

class WeatherArtwork;

class WeatherScreen final {
public:
    esp_err_t create(lv_obj_t* parent, WeatherArtwork& artwork);
    esp_err_t update(const std::tm* localTime, const char* status, const WeatherData& weather,
                     const IndoorData& indoor);
    void nextDesign();

private:
    void applyLayout();
    void applyBackground();

    lv_obj_t* background_ = nullptr;
    lv_obj_t* time_ = nullptr;
    lv_obj_t* date_ = nullptr;
    lv_obj_t* outdoor_ = nullptr;
    lv_obj_t* conditions_ = nullptr;
    lv_obj_t* source_ = nullptr;
    lv_obj_t* dewTitle_ = nullptr;
    lv_obj_t* dew_ = nullptr;
    lv_obj_t* humidity_ = nullptr;
    lv_obj_t* wind_ = nullptr;
    lv_obj_t* rooms_[IndoorData::ROOM_COUNT] = {};
    unsigned design_ = 0;
    WeatherCondition condition_ = WeatherCondition::unavailable;
    bool daylight_ = false;
    WeatherArtwork* artwork_ = nullptr;
    int requestedScene_[WEATHER_DESIGN_COUNT] = {-1, -1};
    int displayedScene_[WEATHER_DESIGN_COUNT] = {-1, -1};
    int64_t requestedAt_[WEATHER_DESIGN_COUNT] = {};
    uint8_t* artworkPixels_[WEATHER_DESIGN_COUNT] = {};
    lv_image_dsc_t artworkDescriptor_[WEATHER_DESIGN_COUNT] = {};
};
