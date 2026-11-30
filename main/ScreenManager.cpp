// #############################################################################
// ##                                                                         ##
// ## ScreenManager.cpp                         (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "ScreenManager.hpp"

#include "Display.hpp"
#include "esp_log.h"

namespace {
constexpr char TAG[] = "SCREEN_MANAGER";
constexpr uint32_t SCREEN_TRANSITION_MS = 250;
}

esp_err_t ScreenManager::initialize(Display& display)
{
    if (initialized_) {
        return ESP_OK;
    }

    Display::LockGuard lock(display);
    if (lock.status() != ESP_OK) {
        return lock.status();
    }

    screens_[FIRST_SCREEN] = lv_screen_active();
    if (screens_[FIRST_SCREEN] == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    screens_[SECOND_SCREEN] = lv_obj_create(nullptr);
    if (screens_[SECOND_SCREEN] == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    esp_err_t error = messageScreen_.create(screens_[FIRST_SCREEN], "Hello, World!");
    if (error != ESP_OK) {
        return error;
    }

    error = clockScreen_.create(screens_[SECOND_SCREEN]);
    if (error != ESP_OK) {
        return error;
    }

    for (lv_obj_t* screen : screens_) {
        if (lv_obj_add_event_cb(screen, gestureEventHandler, LV_EVENT_GESTURE, this) == nullptr) {
            return ESP_ERR_NO_MEM;
        }
    }

    initialized_ = true;
    return ESP_OK;
}

esp_err_t ScreenManager::updateClock(Display& display, const char* time, const char* date)
{
    if (!initialized_) {
        return ESP_ERR_INVALID_STATE;
    }

    Display::LockGuard lock(display, 1000);
    if (lock.status() != ESP_OK) {
        return lock.status();
    }

    return clockScreen_.update(time, date);
}

void ScreenManager::gestureEventHandler(lv_event_t* event)
{
    auto* manager = static_cast<ScreenManager*>(lv_event_get_user_data(event));
    lv_indev_t* inputDevice = lv_indev_active();
    if (manager == nullptr || inputDevice == nullptr) {
        ESP_LOGE(TAG, "Gesture event is missing its screen manager or input device");
        return;
    }

    manager->handleGesture(lv_indev_get_gesture_dir(inputDevice));
}

void ScreenManager::handleGesture(lv_dir_t direction)
{
    if (direction == LV_DIR_LEFT && activeScreen_ == FIRST_SCREEN) {
        lv_screen_load_anim(screens_[SECOND_SCREEN], LV_SCREEN_LOAD_ANIM_MOVE_LEFT,
                            SCREEN_TRANSITION_MS, 0, false);
        activeScreen_ = SECOND_SCREEN;
    } else if (direction == LV_DIR_RIGHT && activeScreen_ == SECOND_SCREEN) {
        lv_screen_load_anim(screens_[FIRST_SCREEN], LV_SCREEN_LOAD_ANIM_MOVE_RIGHT,
                            SCREEN_TRANSITION_MS, 0, false);
        activeScreen_ = FIRST_SCREEN;
    }
}
