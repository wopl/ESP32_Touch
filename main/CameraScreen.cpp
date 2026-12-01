// #############################################################################
// ##                                                                         ##
// ## CameraScreen.cpp                          (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "CameraScreen.hpp"

#include <cstdio>

#include "CameraStream.hpp"

namespace {
constexpr uint32_t REFRESH_PERIOD_MS = 50;
}

esp_err_t CameraScreen::create(lv_obj_t* parent, CameraStream& stream)
{
    if (parent == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    stream_ = &stream;
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, LV_PART_MAIN);

    image_ = lv_image_create(parent);
    label_ = lv_label_create(parent);
    if (image_ == nullptr || label_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_obj_add_flag(image_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(image_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(image_, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_style_text_color(label_, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(label_, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_align(label_, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_add_flag(label_, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_label_set_text(label_, "CAM");
    lv_obj_center(label_);

    return lv_timer_create(timerHandler, REFRESH_PERIOD_MS, this) != nullptr
               ? ESP_OK
               : ESP_ERR_NO_MEM;
}

void CameraScreen::reset()
{
    lv_obj_add_flag(image_, LV_OBJ_FLAG_HIDDEN);
    lv_image_set_src(image_, nullptr);
    lv_obj_remove_flag(label_, LV_OBJ_FLAG_HIDDEN);
    char text[32] = {};
    std::snprintf(text, sizeof(text), "%s\nVerbinde ...", stream_->cameraName());
    lv_label_set_text(label_, text);
    lv_obj_center(label_);
}

void CameraScreen::timerHandler(lv_timer_t* timer)
{
    static_cast<CameraScreen*>(lv_timer_get_user_data(timer))->refresh();
}

void CameraScreen::refresh()
{
    if (!stream_->isActive()) {
        return;
    }
    const lv_image_dsc_t* frame = stream_->takeFrame();
    if (frame != nullptr) {
        lv_image_set_src(image_, frame);
        lv_obj_center(image_);
        lv_obj_remove_flag(image_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(label_, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    const CameraStream::State state = stream_->state();
    const bool failed = state == CameraStream::State::ERROR ||
                        state == CameraStream::State::NOT_CONFIGURED;
    if (!failed && !lv_obj_has_flag(image_, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }
    lv_obj_add_flag(image_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(label_, LV_OBJ_FLAG_HIDDEN);
    const char* name = stream_->cameraName();
    char text[48] = {};
    std::snprintf(text, sizeof(text), "%s\nVerbinde ...", name);
    if (state == CameraStream::State::NOT_CONFIGURED) {
        std::snprintf(text, sizeof(text), "%s\nZugangsdaten fehlen", name);
    } else if (state == CameraStream::State::ERROR) {
        std::snprintf(text, sizeof(text), "%s\nnicht erreichbar", name);
    }
    lv_label_set_text(label_, text);
    lv_obj_center(label_);
}
