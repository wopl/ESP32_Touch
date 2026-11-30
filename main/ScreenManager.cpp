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

void prepareInput(lv_obj_t* object)
{
    lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(object, LV_OBJ_FLAG_EVENT_BUBBLE);

    const uint32_t childCount = lv_obj_get_child_count(object);
    for (uint32_t index = 0; index < childCount; ++index) {
        prepareInput(lv_obj_get_child(object, index));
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
        prepareInput(screen);
        if (lv_obj_add_event_cb(screen, gestureEventHandler, LV_EVENT_GESTURE, this) == nullptr) {
            return ESP_ERR_NO_MEM;
        }
        if (lv_obj_add_event_cb(screen, tapEventHandler, LV_EVENT_CLICKED, this) == nullptr) {
            return ESP_ERR_NO_MEM;
        }
    }

    initialized_ = true;
    return ESP_OK;
}

esp_err_t ScreenManager::updateClock(Display& display, const std::tm* localTime,
                                     const std::tm* utcTime, const char* status,
                                     const char* date)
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

    return clockDesigns_[activeScreen_ - 1]->update(localTime, utcTime, status, date);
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

void ScreenManager::tapEventHandler(lv_event_t* event)
{
    auto* manager = static_cast<ScreenManager*>(lv_event_get_user_data(event));
    lv_indev_t* inputDevice = lv_indev_active();
    if (manager == nullptr || inputDevice == nullptr) {
        ESP_LOGE(TAG, "Tap event is missing its screen manager or input device");
        return;
    }
    if (manager->activeScreen_ == FIRST_SCREEN ||
        lv_event_get_current_target(event) != manager->screens_[manager->activeScreen_] ||
        lv_indev_get_gesture_dir(inputDevice) != LV_DIR_NONE) {
        return;
    }

    manager->selectedClock_ = (manager->selectedClock_ + 1) % CLOCK_DESIGN_COUNT;
    manager->activeScreen_ = manager->selectedClock_ + 1;
    ESP_LOGI(TAG, "Switching to clock design %u",
             static_cast<unsigned>(manager->selectedClock_));
    lv_screen_load(manager->screens_[manager->activeScreen_]);
}

void ScreenManager::handleGesture(lv_dir_t direction)
{
    if (direction == LV_DIR_LEFT && activeScreen_ == FIRST_SCREEN) {
        activeScreen_ = selectedClock_ + 1;
    } else if (direction == LV_DIR_RIGHT && activeScreen_ != FIRST_SCREEN) {
        activeScreen_ = FIRST_SCREEN;
    } else {
        return;
    }

    ESP_LOGI(TAG, "Switching to screen %u", static_cast<unsigned>(activeScreen_));
    lv_screen_load(screens_[activeScreen_]);
}
