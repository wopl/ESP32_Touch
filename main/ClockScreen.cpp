// #############################################################################
// ##                                                                         ##
// ## ClockScreen.cpp                           (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "ClockScreen.hpp"

esp_err_t ClockScreen::create(lv_obj_t* parent)
{
    if (parent == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    lv_obj_set_style_bg_color(parent, lv_color_hex(0x101820), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t* greetingLabel = lv_label_create(parent);
    if (greetingLabel == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    lv_label_set_text(greetingLabel, "Hello, Wolfram!");
    lv_obj_set_style_text_color(greetingLabel, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(greetingLabel, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_add_flag(greetingLabel, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_align(greetingLabel, LV_ALIGN_CENTER, 0, -70);

    timeLabel_ = lv_label_create(parent);
    if (timeLabel_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    lv_label_set_text(timeLabel_, "Connecting to Wi-Fi...");
    lv_obj_set_style_text_color(timeLabel_, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(timeLabel_, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_add_flag(timeLabel_, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_center(timeLabel_);

    dateLabel_ = lv_label_create(parent);
    if (dateLabel_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    lv_obj_set_style_text_color(dateLabel_, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(dateLabel_, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_add_flag(dateLabel_, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_align(dateLabel_, LV_ALIGN_CENTER, 0, 55);

    return ESP_OK;
}

esp_err_t ClockScreen::update(const char* time, const char* date) const
{
    if (timeLabel_ == nullptr || dateLabel_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    if (time == nullptr || date == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    lv_label_set_text(timeLabel_, time);
    lv_label_set_text(dateLabel_, date);
    return ESP_OK;
}
