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

void disableScrolling(lv_obj_t* object)
{
    lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);

    const uint32_t childCount = lv_obj_get_child_count(object);
    for (uint32_t index = 0; index < childCount; ++index) {
        disableScrolling(lv_obj_get_child(object, index));
    }
}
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

    esp_err_t error = messageScreen_.create(screens_[FIRST_SCREEN], "Hello, World!");
    if (error != ESP_OK) {
        return error;
    }

    for (std::size_t index = 0; index < CLOCK_DESIGN_COUNT; ++index) {
        const std::size_t screenIndex = index + 1;
        screens_[screenIndex] = lv_obj_create(nullptr);
        if (screens_[screenIndex] == nullptr) {
            return ESP_ERR_NO_MEM;
        }

        error = clockDesigns_[index]->create(screens_[screenIndex]);
        if (error != ESP_OK) {
            return error;
        }
    }

    for (lv_obj_t* screen : screens_) {
        disableScrolling(screen);
        if (lv_obj_add_event_cb(screen, gestureEventHandler, LV_EVENT_GESTURE, this) == nullptr) {
            return ESP_ERR_NO_MEM;
        }
    }

    initialized_ = true;
    return ESP_OK;
}

esp_err_t ScreenManager::updateClock(Display& display, const std::tm* localTime,
                                     const char* status, const char* date)
{
    if (!initialized_) {
        return ESP_ERR_INVALID_STATE;
    }

    Display::LockGuard lock(display, 1000);
    if (lock.status() != ESP_OK) {
        return lock.status();
    }

    if (activeScreen_ == FIRST_SCREEN) {
        return ESP_OK;
    }

    return clockDesigns_[activeScreen_ - 1]->update(localTime, status, date);
}

void ScreenManager::gestureEventHandler(lv_event_t* event)
{
    auto* manager = static_cast<ScreenManager*>(lv_event_get_user_data(event));
    lv_indev_t* inputDevice = lv_indev_active();
    if (manager == nullptr || inputDevice == nullptr) {
        ESP_LOGE(TAG, "Gesture event is missing its screen manager or input device");
        return;
    }

    const lv_dir_t direction = lv_indev_get_gesture_dir(inputDevice);
    ESP_LOGI(TAG, "Gesture detected, direction=%d", static_cast<int>(direction));
    manager->handleGesture(direction);
}

void ScreenManager::handleGesture(lv_dir_t direction)
{
    if (direction == LV_DIR_LEFT && activeScreen_ + 1 < SCREEN_COUNT) {
        ++activeScreen_;
    } else if (direction == LV_DIR_RIGHT && activeScreen_ > FIRST_SCREEN) {
        --activeScreen_;
    } else {
        return;
    }

    ESP_LOGI(TAG, "Switching to screen %u", static_cast<unsigned>(activeScreen_));
    lv_screen_load(screens_[activeScreen_]);
}
