// #############################################################################
// ##                                                                         ##
// ## MessageScreen.cpp                         (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "MessageScreen.hpp"

esp_err_t MessageScreen::create(lv_obj_t* parent, const char* message) const
{
    if (parent == nullptr || message == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    lv_obj_set_style_bg_color(parent, lv_color_hex(0x101820), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t* label = lv_label_create(parent);
    if (label == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    lv_label_set_text(label, message);
    lv_obj_set_style_text_color(label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_add_flag(label, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_center(label);

    return ESP_OK;
}
