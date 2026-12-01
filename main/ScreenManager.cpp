// #############################################################################
// ##                                                                         ##
// ## ScreenManager.cpp                         (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "ScreenManager.hpp"

#include <algorithm>
#include <cstdlib>

#include "Display.hpp"
#include "esp_log.h"

namespace {
constexpr char TAG[] = "SCREEN_MANAGER";
constexpr int MIN_BEDSIDE_BRIGHTNESS = 1;
constexpr int MAX_BEDSIDE_BRIGHTNESS = 100;
constexpr int FULL_RANGE_DRAG_PIXELS = 200;
constexpr int DRAG_THRESHOLD_PIXELS = 12;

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

esp_err_t ScreenManager::initialize(Display& display, WeatherArtwork& artwork)
{
    if (initialized_) {
        return ESP_OK;
    }

    Display::LockGuard lock(display);
    if (lock.status() != ESP_OK) {
        return lock.status();
    }

    // Create home screen (index 0)
    screens_[HOME_SCREEN] = lv_screen_active();
    if (screens_[HOME_SCREEN] == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t error = homeScreen_.create(screens_[HOME_SCREEN], homeScreenTapEventHandler, this);
    if (error != ESP_OK) {
        return error;
    }

    // Create weather screen (index 1)
    screens_[WEATHER_SCREEN] = lv_obj_create(nullptr);
    if (screens_[WEATHER_SCREEN] == nullptr) {
        return ESP_ERR_NO_MEM;
    }

    error = weatherScreen_.create(screens_[WEATHER_SCREEN], artwork);
    if (error != ESP_OK) {
        return error;
    }

    // Create clock screens (indices 2-4)
    for (std::size_t index = 0; index < CLOCK_DESIGN_COUNT; ++index) {
        const std::size_t screenIndex = FIRST_CLOCK + index;
        screens_[screenIndex] = lv_obj_create(nullptr);
        if (screens_[screenIndex] == nullptr) {
            return ESP_ERR_NO_MEM;
        }

        error = clockDesigns_[index]->create(screens_[screenIndex]);
        if (error != ESP_OK) {
            return error;
        }
    }

    // Set up event handlers for all screens
    for (lv_obj_t* screen : screens_) {
        prepareInput(screen);
        if (lv_obj_add_event_cb(screen, gestureEventHandler, LV_EVENT_GESTURE, this) == nullptr) {
            return ESP_ERR_NO_MEM;
        }
        if (lv_obj_add_event_cb(screen, tapEventHandler, LV_EVENT_CLICKED, this) == nullptr) {
            return ESP_ERR_NO_MEM;
        }
    }

    const lv_event_code_t touchEvents[] = {
        LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST
    };
    for (lv_event_code_t code : touchEvents) {
        if (lv_obj_add_event_cb(screens_[BEDSIDE_SCREEN], bedsideTouchEventHandler,
                                code, this) == nullptr) {
            return ESP_ERR_NO_MEM;
        }
    }

    display_ = &display;
    initialized_ = true;
    return ESP_OK;
}

esp_err_t ScreenManager::updateClock(Display& display, const std::tm* localTime,
                                     const std::tm* utcTime, const char* status,
                                     const char* date, const WeatherData& weather,
                                     const IndoorData& indoor)
{
    if (!initialized_) {
        return ESP_ERR_INVALID_STATE;
    }

    Display::LockGuard lock(display, 1000);
    if (lock.status() != ESP_OK) {
        return lock.status();
    }

    if (activeScreen_ == HOME_SCREEN) {
        return ESP_OK;  // Home screen doesn't need updating
    }

    if (activeScreen_ == WEATHER_SCREEN) {
        return weatherScreen_.update(localTime, status, weather, indoor);
    }

    return clockDesigns_[activeScreen_ - FIRST_CLOCK]->update(localTime, utcTime, status, date);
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
    if (manager->activeScreen_ == BEDSIDE_SCREEN && manager->bedsideDragged_) {
        return;
    }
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
    if (lv_event_get_current_target(event) != manager->screens_[manager->activeScreen_] ||
        (manager->activeScreen_ == BEDSIDE_SCREEN && manager->bedsideDragged_) ||
        lv_indev_get_gesture_dir(inputDevice) != LV_DIR_NONE) {
        return;
    }
    
    if (manager->activeScreen_ == WEATHER_SCREEN) {
        manager->weatherScreen_.nextDesign();
        return;
    }

    const std::size_t nextClock = (manager->selectedClock_ + 1) % CLOCK_DESIGN_COUNT;
    const esp_err_t error = manager->showScreen(nextClock + FIRST_CLOCK);
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "Could not switch clock: %s", esp_err_to_name(error));
        return;
    }
    manager->selectedClock_ = nextClock;
    ESP_LOGI(TAG, "Switching to clock design %u", static_cast<unsigned>(nextClock));
}

void ScreenManager::homeScreenTapEventHandler(lv_event_t* event)
{
    auto* manager = static_cast<ScreenManager*>(lv_event_get_user_data(event));
    if (manager == nullptr) {
        ESP_LOGE(TAG, "Home screen tap event is missing its screen manager");
        return;
    }
    
    const lv_obj_t* target = static_cast<lv_obj_t*>(lv_event_get_current_target(event));
    manager->handleHomeScreenTap(target);
}

void ScreenManager::handleHomeScreenTap(const lv_obj_t* object)
{
    if (object == nullptr) {
        return;
    }
    
    const int area = homeScreen_.areaFor(object);
    if (area < 0 || area >= static_cast<int>(HomeScreen::AREA_COUNT)) {
        return;
    }
    
    // Map tiles to screens:
    // Tile 0 (top-left): Weather
    // Tile 1 (top-mid): Clock 1 (Locomotive)
    // Tile 2 (top-right): Clock 2 (Aviator)
    // Tile 3 (bottom-left): Clock 3 (Bedside)
    
    std::size_t targetScreen;
    switch (area) {
        case 0: targetScreen = WEATHER_SCREEN; break;
        case 1: targetScreen = FIRST_CLOCK + 0; break;
        case 2: targetScreen = FIRST_CLOCK + 1; break;
        case 3: targetScreen = FIRST_CLOCK + 2; break;
        default: return;
    }
    
    const esp_err_t error = showScreen(targetScreen);
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "Could not switch to screen %u: %s",
                 static_cast<unsigned>(targetScreen), esp_err_to_name(error));
        return;
    }
    
    if (targetScreen >= FIRST_CLOCK) {
        selectedClock_ = targetScreen - FIRST_CLOCK;
    }
    
    ESP_LOGI(TAG, "Home screen tile %d → screen %u", area, static_cast<unsigned>(targetScreen));
}

void ScreenManager::bedsideTouchEventHandler(lv_event_t* event)
{
    auto* manager = static_cast<ScreenManager*>(lv_event_get_user_data(event));
    if (manager == nullptr) {
        ESP_LOGE(TAG, "Bedside touch event is missing its screen manager");
        return;
    }
    if (manager->activeScreen_ != BEDSIDE_SCREEN ||
        lv_event_get_current_target(event) != manager->screens_[BEDSIDE_SCREEN]) {
        return;
    }

    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        manager->bedsidePressActive_ = false;
        return;
    }
    lv_indev_t* inputDevice = lv_indev_active();
    if (inputDevice == nullptr) {
        ESP_LOGE(TAG, "Bedside touch event is missing its input device");
        return;
    }
    lv_point_t point = {};
    lv_indev_get_point(inputDevice, &point);
    if (code == LV_EVENT_PRESSED) {
        manager->bedsidePressPoint_ = point;
        manager->bedsidePressBrightness_ = manager->bedsideBrightness_;
        manager->bedsideDragAxis_ = DragAxis::pending;
        manager->bedsidePressActive_ = true;
        manager->bedsideDragged_ = false;
    } else if (code == LV_EVENT_PRESSING && manager->bedsidePressActive_) {
        const esp_err_t error = manager->adjustBedsideBrightness(point);
        if (error != ESP_OK) {
            ESP_LOGE(TAG, "Could not adjust bedside brightness: %s", esp_err_to_name(error));
        }
    }
}

void ScreenManager::handleGesture(lv_dir_t direction)
{
    std::size_t nextScreen = activeScreen_;
    
    // From home screen: Swipe left → Weather
    if (direction == LV_DIR_LEFT && activeScreen_ == HOME_SCREEN) {
        nextScreen = WEATHER_SCREEN;
    }
    // From weather screen: Swipe right → Home, Swipe left → first clock
    else if (activeScreen_ == WEATHER_SCREEN) {
        if (direction == LV_DIR_RIGHT) {
            nextScreen = HOME_SCREEN;
        } else if (direction == LV_DIR_LEFT) {
            nextScreen = FIRST_CLOCK + selectedClock_;
        } else {
            return;
        }
    }
    // From clock screen: Swipe right → Weather or Home
    else if (activeScreen_ >= FIRST_CLOCK && activeScreen_ < FIRST_CLOCK + CLOCK_DESIGN_COUNT) {
        if (direction == LV_DIR_RIGHT) {
            nextScreen = WEATHER_SCREEN;
        } else {
            return;
        }
    } else {
        return;
    }

    const esp_err_t error = showScreen(nextScreen);
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "Could not switch screen: %s", esp_err_to_name(error));
        return;
    }
    ESP_LOGI(TAG, "Switching to screen %u", static_cast<unsigned>(nextScreen));
}

esp_err_t ScreenManager::showScreen(std::size_t screenIndex)
{
    if (display_ == nullptr || screenIndex >= SCREEN_COUNT || screens_[screenIndex] == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    if (screenIndex == BEDSIDE_SCREEN && activeScreen_ != BEDSIDE_SCREEN) {
        int previousBrightness = 0;
        esp_err_t error = display_->getBrightness(previousBrightness);
        if (error != ESP_OK) {
            return error;
        }
        error = bedsideClock_.setBrightness(bedsideBrightness_);
        if (error != ESP_OK) {
            return error;
        }
        error = display_->setBrightness(bedsideBrightness_);
        if (error != ESP_OK) {
            return error;
        }
        normalBrightness_ = previousBrightness;
    } else if (activeScreen_ == BEDSIDE_SCREEN && screenIndex != BEDSIDE_SCREEN) {
        const esp_err_t error = display_->setBrightness(normalBrightness_);
        if (error != ESP_OK) {
            return error;
        }
    }

    bedsidePressActive_ = false;
    bedsideDragged_ = false;
    activeScreen_ = screenIndex;
    lv_screen_load(screens_[activeScreen_]);
    return ESP_OK;
}

esp_err_t ScreenManager::adjustBedsideBrightness(const lv_point_t& point)
{
    if (display_ == nullptr || activeScreen_ != BEDSIDE_SCREEN) {
        return ESP_ERR_INVALID_STATE;
    }

    const int dx = point.x - bedsidePressPoint_.x;
    const int dy = point.y - bedsidePressPoint_.y;
    if (bedsideDragAxis_ == DragAxis::pending) {
        if (std::max(std::abs(dx), std::abs(dy)) < DRAG_THRESHOLD_PIXELS) {
            return ESP_OK;
        }
        bedsideDragAxis_ = std::abs(dy) > std::abs(dx)
                               ? DragAxis::vertical : DragAxis::horizontal;
    }
    if (bedsideDragAxis_ != DragAxis::vertical) {
        return ESP_OK;
    }
    bedsideDragged_ = true;

    const int distance = -dy;
    const int change = (std::abs(distance) * (MAX_BEDSIDE_BRIGHTNESS - MIN_BEDSIDE_BRIGHTNESS) +
                        FULL_RANGE_DRAG_PIXELS / 2) / FULL_RANGE_DRAG_PIXELS;
    const int requestedBrightness = bedsidePressBrightness_ +
                                    (distance >= 0 ? change : -change);
    const int nextBrightness = std::max(MIN_BEDSIDE_BRIGHTNESS,
                                        std::min(requestedBrightness, MAX_BEDSIDE_BRIGHTNESS));
    if (nextBrightness == bedsideBrightness_) {
        return ESP_OK;
    }
    const esp_err_t error = display_->setBrightness(nextBrightness);
    if (error != ESP_OK) {
        return error;
    }
    bedsideBrightness_ = nextBrightness;
    return bedsideClock_.setBrightness(bedsideBrightness_);
}
