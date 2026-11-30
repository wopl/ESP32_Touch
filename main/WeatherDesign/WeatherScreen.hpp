#pragma once

#include <ctime>

#include "esp_err.h"
#include "lvgl.h"

#include "WeatherData.hpp"

class WeatherArtwork;

class WeatherScreen final {
public:
    esp_err_t create(lv_obj_t* parent, WeatherArtwork& artwork);
    esp_err_t update(const std::tm* localTime, const char* status, const WeatherData& weather);
    void nextDesign();

private:
    enum class Sky { unavailable, original, overcast };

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
    lv_obj_t* rooms_[3] = {};
    lv_obj_t* examples_ = nullptr;
    unsigned design_ = 0;
    Sky sky_ = Sky::unavailable;
    WeatherArtwork* artwork_ = nullptr;
    int requestedScene_ = -1;
    uint8_t* artworkPixels_ = nullptr;
    lv_image_dsc_t artworkDescriptor_ = {};
};
