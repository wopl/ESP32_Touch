// #############################################################################
// ##                                                                         ##
// ## ScreenManager.cpp                         (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#include "ScreenManager.hpp"

#include <cstdint>
#include <cstring>

#include "CameraStream.hpp"
#include "Display.hpp"
#include "esp_log.h"

namespace {
constexpr char TAG[] = "SCREEN_MANAGER";
constexpr std::size_t WARNING_FONT_GLYPH_COUNT = 7;
constexpr std::size_t WARNING_FONT_BITMAP_WIDTH = 24;
constexpr std::size_t WARNING_FONT_BITMAP_HEIGHT = 24;

struct WarningGlyphMapping {
    uint32_t character;
    uint32_t baseCharacter;
    bool expandToDoubleS;
};

constexpr WarningGlyphMapping WARNING_GLYPH_MAPPINGS[WARNING_FONT_GLYPH_COUNT] = {
    {0x00E4, 'a', false},
    {0x00F6, 'o', false},
    {0x00FC, 'u', false},
    {0x00C4, 'A', false},
    {0x00D6, 'O', false},
    {0x00DC, 'U', false},
    {0x00DF, 's', true},
};

struct WarningGlyphCache {
    bool ready = false;
    uint16_t width = 0;
    uint16_t height = 0;
    int16_t offsetX = 0;
    int16_t offsetY = 0;
    uint8_t bitmap[WARNING_FONT_BITMAP_WIDTH * WARNING_FONT_BITMAP_HEIGHT] = {};
};

WarningGlyphCache warningGlyphCache[WARNING_FONT_GLYPH_COUNT] = {};
lv_font_t warningFont = {};

int warningGlyphIndex(uint32_t character)
{
    for (std::size_t index = 0; index < WARNING_FONT_GLYPH_COUNT; ++index) {
        if (WARNING_GLYPH_MAPPINGS[index].character == character) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

bool copyBaseGlyph(const lv_font_glyph_dsc_t& source, const uint8_t* bitmap,
                   WarningGlyphCache& destination, uint16_t destinationX,
                   uint16_t destinationY)
{
    if (bitmap == nullptr || source.format != LV_FONT_GLYPH_FORMAT_A4 ||
        destinationX + source.box_w > WARNING_FONT_BITMAP_WIDTH ||
        destinationY + source.box_h > WARNING_FONT_BITMAP_HEIGHT) {
        return false;
    }

    for (uint16_t y = 0; y < source.box_h; ++y) {
        for (uint16_t x = 0; x < source.box_w; ++x) {
            const uint32_t sourcePixel = source.stride == 0
                ? static_cast<uint32_t>(y) * source.box_w + x
                : static_cast<uint32_t>(y) * source.stride * 2 + x;
            const uint8_t packed = bitmap[sourcePixel / 2];
            const uint8_t alpha = static_cast<uint8_t>((sourcePixel & 1U) == 0
                ? packed >> 4
                : packed & 0x0F);
            destination.bitmap[(destinationY + y) * WARNING_FONT_BITMAP_WIDTH +
                               destinationX + x] = static_cast<uint8_t>(alpha * 17);
        }
    }
    return true;
}

const uint8_t* rawBaseGlyphBitmap(lv_font_glyph_dsc_t& glyph)
{
    if (glyph.resolved_font == nullptr ||
        glyph.resolved_font->get_glyph_bitmap == nullptr) {
        return nullptr;
    }
    glyph.req_raw_bitmap = 1;
    return static_cast<const uint8_t*>(
        glyph.resolved_font->get_glyph_bitmap(&glyph, nullptr));
}

bool prepareWarningGlyph(std::size_t index)
{
    WarningGlyphCache& cache = warningGlyphCache[index];
    if (cache.ready) {
        return true;
    }

    const WarningGlyphMapping& mapping = WARNING_GLYPH_MAPPINGS[index];
    lv_font_glyph_dsc_t base = {};
    const uint32_t baseNext = mapping.expandToDoubleS ? 's' : 0;
    if (!lv_font_get_glyph_dsc(&lv_font_montserrat_18, &base,
                               mapping.baseCharacter, baseNext)) {
        ESP_LOGE(TAG, "Missing base glyph for warning ticker U+%04lX",
                 static_cast<unsigned long>(mapping.character));
        return false;
    }

    const uint8_t* baseBitmap = rawBaseGlyphBitmap(base);
    if (baseBitmap == nullptr) {
        ESP_LOGE(TAG, "Could not read base glyph for warning ticker U+%04lX",
                 static_cast<unsigned long>(mapping.character));
        return false;
    }

    cache.offsetX = base.ofs_x;
    cache.offsetY = base.ofs_y;
    if (mapping.expandToDoubleS) {
        lv_font_glyph_dsc_t second = {};
        if (!lv_font_get_glyph_dsc(&lv_font_montserrat_18, &second,
                                   mapping.baseCharacter, 0)) {
            ESP_LOGE(TAG, "Missing second base glyph for warning ticker U+%04lX",
                     static_cast<unsigned long>(mapping.character));
            return false;
        }
        const uint8_t* secondBitmap = rawBaseGlyphBitmap(second);
        cache.width = static_cast<uint16_t>(base.adv_w + second.box_w);
        cache.height = base.box_h;
        if (!copyBaseGlyph(base, baseBitmap, cache, 0, 0) ||
            !copyBaseGlyph(second, secondBitmap, cache, base.adv_w, 0)) {
            ESP_LOGE(TAG, "Could not compose warning ticker glyph U+%04lX",
                     static_cast<unsigned long>(mapping.character));
            return false;
        }
    } else {
        cache.width = base.box_w;
        cache.height = static_cast<uint16_t>(base.box_h + 3);
        if (cache.width < 6 || !copyBaseGlyph(base, baseBitmap, cache, 0, 3)) {
            ESP_LOGE(TAG, "Could not compose warning ticker glyph U+%04lX",
                     static_cast<unsigned long>(mapping.character));
            return false;
        }

        const uint16_t firstDotX = static_cast<uint16_t>((cache.width - 6) / 2);
        for (uint16_t y = 0; y < 2; ++y) {
            for (uint16_t x = 0; x < 2; ++x) {
                cache.bitmap[y * WARNING_FONT_BITMAP_WIDTH + firstDotX + x] = 255;
                cache.bitmap[y * WARNING_FONT_BITMAP_WIDTH + firstDotX + 4 + x] = 255;
            }
        }
    }

    cache.ready = true;
    return true;
}

bool warningFontGetGlyphDescription(const lv_font_t*, lv_font_glyph_dsc_t* glyph,
                                    uint32_t character, uint32_t characterNext)
{
    const int index = warningGlyphIndex(character);
    if (index < 0 || !prepareWarningGlyph(static_cast<std::size_t>(index))) {
        return false;
    }

    const WarningGlyphMapping& mapping = WARNING_GLYPH_MAPPINGS[index];
    WarningGlyphCache& cache = warningGlyphCache[index];
    lv_font_glyph_dsc_t base = {};
    if (!lv_font_get_glyph_dsc(&lv_font_montserrat_18, &base,
                               mapping.baseCharacter, characterNext)) {
        ESP_LOGE(TAG, "Missing base glyph metrics for warning ticker U+%04lX",
                 static_cast<unsigned long>(mapping.character));
        return false;
    }
    if (mapping.expandToDoubleS) {
        if (!lv_font_get_glyph_dsc(&lv_font_montserrat_18, &base,
                                   mapping.baseCharacter, 's')) {
            ESP_LOGE(TAG, "Could not resolve first glyph for warning ticker U+00DF");
            return false;
        }
        lv_font_glyph_dsc_t second = {};
        if (!lv_font_get_glyph_dsc(&lv_font_montserrat_18, &second,
                                   mapping.baseCharacter, characterNext)) {
            ESP_LOGE(TAG, "Could not resolve second glyph for warning ticker U+00DF");
            return false;
        }
        glyph->adv_w = static_cast<uint16_t>(base.adv_w + second.adv_w);
    } else {
        glyph->adv_w = base.adv_w;
    }
    glyph->box_w = cache.width;
    glyph->box_h = cache.height;
    glyph->ofs_x = cache.offsetX;
    glyph->ofs_y = cache.offsetY;
    glyph->stride = WARNING_FONT_BITMAP_WIDTH;
    glyph->format = LV_FONT_GLYPH_FORMAT_A8;
    glyph->gid.index = character;
    return true;
}

const void* warningFontGetGlyphBitmap(lv_font_glyph_dsc_t* glyph, lv_draw_buf_t*)
{
    const int index = warningGlyphIndex(glyph->gid.index);
    if (index < 0 || !prepareWarningGlyph(static_cast<std::size_t>(index))) {
        return nullptr;
    }
    return warningGlyphCache[index].bitmap;
}

void initializeWarningFont()
{
    warningFont.get_glyph_dsc = warningFontGetGlyphDescription;
    warningFont.get_glyph_bitmap = warningFontGetGlyphBitmap;
    warningFont.line_height = lv_font_get_line_height(&lv_font_montserrat_18) + 3;
    warningFont.base_line = lv_font_montserrat_18.base_line + 3;
    warningFont.kerning = LV_FONT_KERNING_NORMAL;
    warningFont.static_bitmap = 1;
    warningFont.underline_position = lv_font_montserrat_18.underline_position;
    warningFont.underline_thickness = lv_font_montserrat_18.underline_thickness;
    warningFont.fallback = &lv_font_montserrat_18;
}

uint32_t warningScrollDuration(const char* text)
{
    constexpr int32_t CIRCULAR_SPACING_CHARS = 3;
    constexpr uint32_t WARNING_SCROLL_SPEED = 30;
    lv_point_t textSize = {};
    lv_text_get_size(&textSize, text, &warningFont, 0, 0, LV_COORD_MAX,
                     LV_TEXT_FLAG_EXPAND);

    const int32_t scrollDistance = textSize.x +
        lv_font_get_glyph_width(&warningFont, ' ', ' ') * CIRCULAR_SPACING_CHARS;
    if (scrollDistance <= 0) {
        return 0;
    }

    return lv_anim_speed_to_time(WARNING_SCROLL_SPEED, 0, scrollDistance);
}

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

esp_err_t ScreenManager::initialize(Display& display, WeatherArtwork& artwork, CameraStream& camera)
{
    if (initialized_) {
        return ESP_OK;
    }

    Display::LockGuard lock(display);
    if (lock.status() != ESP_OK) {
        return lock.status();
    }

    initializeWarningFont();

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

    screens_[CAM_SCREEN] = lv_obj_create(nullptr);
    if (screens_[CAM_SCREEN] == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    error = cameraScreen_.create(screens_[CAM_SCREEN], camera);
    if (error != ESP_OK) {
        return error;
    }

    // Set up event handlers for all screens
    for (lv_obj_t* screen : screens_) {
        prepareInput(screen);
        if (lv_obj_add_event_cb(screen, gestureEventHandler, LV_EVENT_GESTURE, this) == nullptr) {
            return ESP_ERR_NO_MEM;
        }
        if (screen != screens_[HOME_SCREEN] &&
            lv_obj_add_event_cb(screen, tapEventHandler, LV_EVENT_CLICKED, this) == nullptr) {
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

    warningBanner_ = lv_obj_create(lv_layer_top());
    if (warningBanner_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_obj_remove_style_all(warningBanner_);
    lv_obj_set_size(warningBanner_, LV_PCT(100), 28);
    lv_obj_align(warningBanner_, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(warningBanner_, lv_color_hex(0xD00000), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(warningBanner_, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(warningBanner_, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(warningBanner_, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(warningBanner_, 0, LV_PART_MAIN);
    lv_obj_remove_flag(warningBanner_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(warningBanner_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(warningBanner_, LV_OBJ_FLAG_HIDDEN);

    warningLabel_ = lv_label_create(warningBanner_);
    if (warningLabel_ == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    lv_obj_set_width(warningLabel_, LV_PCT(100));
    lv_obj_set_height(warningLabel_, LV_PCT(100));
    lv_obj_set_style_text_color(warningLabel_, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(warningLabel_, &warningFont, LV_PART_MAIN);
    lv_obj_set_style_text_align(warningLabel_, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN);
    lv_obj_set_style_pad_top(warningLabel_, 2, LV_PART_MAIN);
    lv_obj_set_style_pad_left(warningLabel_, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_right(warningLabel_, 8, LV_PART_MAIN);
    lv_label_set_long_mode(warningLabel_, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    lv_label_set_text(warningLabel_, "");
    lv_obj_remove_flag(warningLabel_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(warningLabel_, LV_OBJ_FLAG_SCROLLABLE);

    display_ = &display;
    camera_ = &camera;
    initialized_ = true;
    return ESP_OK;
}

esp_err_t ScreenManager::updateClock(const std::tm* localTime, const std::tm* utcTime,
                                     const char* status,
                                     const WeatherData& weather, const IndoorData& indoor,
                                     const char* ninaWarningText)
{
    if (!initialized_ || display_ == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }

    Display::LockGuard lock(*display_, 1000);
    if (lock.status() != ESP_OK) {
        return lock.status();
    }

    const char* warningText = ninaWarningText != nullptr ? ninaWarningText : "";
    if (std::strcmp(lv_label_get_text(warningLabel_), warningText) != 0) {
        lv_obj_set_style_anim_duration(warningLabel_, warningScrollDuration(warningText),
                                       LV_PART_MAIN);
        lv_label_set_text(warningLabel_, warningText);
        if (warningText[0] == '\0') {
            lv_obj_add_flag(warningBanner_, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_remove_flag(warningBanner_, LV_OBJ_FLAG_HIDDEN);
        }
    }

    homeScreen_.updateClock(localTime);

    const esp_err_t weatherError = weatherScreen_.update(localTime, status, weather, indoor);
    if (weatherError != ESP_OK || activeScreen_ == HOME_SCREEN ||
        activeScreen_ == WEATHER_SCREEN || activeScreen_ == CAM_SCREEN) {
        return weatherError;
    }

    return clockDesigns_[activeScreen_ - FIRST_CLOCK]->update(localTime, utcTime, status);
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
    if (manager->activeScreen_ == BEDSIDE_SCREEN && manager->bedsideGesture_.dragged()) {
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
        (manager->activeScreen_ == BEDSIDE_SCREEN && manager->bedsideGesture_.dragged()) ||
        lv_indev_get_gesture_dir(inputDevice) != LV_DIR_NONE) {
        return;
    }
    
    if (manager->activeScreen_ == CAM_SCREEN) {
        manager->camera_->selectNextCamera();
        manager->cameraScreen_.reset();
        return;
    }

    if (manager->activeScreen_ == WEATHER_SCREEN) {
        manager->weatherScreen_.nextDesign();
        return;
    }

    if (manager->activeScreen_ < FIRST_CLOCK ||
        manager->activeScreen_ >= FIRST_CLOCK + REGULAR_CLOCK_COUNT) {
        return;
    }

    const std::size_t nextClock = (manager->selectedClock_ + 1) % REGULAR_CLOCK_COUNT;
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
    lv_indev_t* inputDevice = lv_indev_active();
    if (manager == nullptr || inputDevice == nullptr) {
        ESP_LOGE(TAG, "Home screen tap event is missing its screen manager or input device");
        return;
    }
    if (manager->activeScreen_ != HOME_SCREEN ||
        lv_indev_get_gesture_dir(inputDevice) != LV_DIR_NONE) {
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
    
    std::size_t targetScreen;
    switch (area) {
        case 0: targetScreen = WEATHER_SCREEN; break;
        case 1: targetScreen = FIRST_CLOCK + selectedClock_; break;
        case 2: targetScreen = BEDSIDE_SCREEN; break;
        case 3: targetScreen = CAM_SCREEN; break;
        default: return;
    }
    
    const esp_err_t error = showScreen(targetScreen);
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "Could not switch to screen %u: %s",
                 static_cast<unsigned>(targetScreen), esp_err_to_name(error));
        return;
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
        manager->bedsideGesture_.end();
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
        manager->bedsideGesture_.begin(point.x, point.y, manager->bedsideBrightness_);
    } else if (code == LV_EVENT_PRESSING) {
        const esp_err_t error = manager->adjustBedsideBrightness(point);
        if (error != ESP_OK) {
            ESP_LOGE(TAG, "Could not adjust bedside brightness: %s", esp_err_to_name(error));
        }
    }
}

void ScreenManager::handleGesture(lv_dir_t direction)
{
    if (direction != LV_DIR_RIGHT || activeScreen_ == HOME_SCREEN) {
        return;
    }

    const esp_err_t error = showScreen(HOME_SCREEN);
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "Could not switch screen: %s", esp_err_to_name(error));
        return;
    }
    ESP_LOGI(TAG, "Returning to home screen");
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
        bedsideBrightness_ = 100;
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

    bedsideGesture_.reset();
    if (screenIndex == CAM_SCREEN && activeScreen_ != CAM_SCREEN) {
        cameraScreen_.reset();
        camera_->setActive(true);
    } else if (activeScreen_ == CAM_SCREEN && screenIndex != CAM_SCREEN) {
        cameraScreen_.reset();
        camera_->setActive(false);
    }
    activeScreen_ = screenIndex;
    lv_screen_load(screens_[activeScreen_]);
    return ESP_OK;
}

esp_err_t ScreenManager::adjustBedsideBrightness(const lv_point_t& point)
{
    if (display_ == nullptr || activeScreen_ != BEDSIDE_SCREEN) {
        return ESP_ERR_INVALID_STATE;
    }

    int nextBrightness = bedsideBrightness_;
    if (!bedsideGesture_.move(point.x, point.y, nextBrightness) ||
        nextBrightness == bedsideBrightness_) {
        return ESP_OK;
    }
    const esp_err_t error = display_->setBrightness(nextBrightness);
    if (error != ESP_OK) {
        return error;
    }
    bedsideBrightness_ = nextBrightness;
    return bedsideClock_.setBrightness(bedsideBrightness_);
}
