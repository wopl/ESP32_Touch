// #############################################################################
// ##                                                                         ##
// ## WeatherScene.hpp                         (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <cstddef>
#include <cstdint>
#include <ctime>

#include "WeatherData.hpp"

constexpr unsigned WEATHER_DESIGN_COUNT = 2;

enum class WeatherCondition {
    unavailable = -1,
    clear,
    partlyCloudy,
    overcast,
    fog,
    rain,
    showers,
    snow,
    thunderstorm,
    hail,
};

WeatherCondition weatherCondition(const WeatherData& weather);
const char* weatherConditionLabel(WeatherCondition condition);
bool isDaylight(const std::tm& utc);
int weatherSceneKey(unsigned design, WeatherCondition condition, bool daylight);
bool weatherSceneFilename(int scene, char* buffer, std::size_t size);
bool keepWeatherArtwork(int displayedScene, unsigned displayedDesign, int requestedScene,
                        unsigned requestedDesign, int64_t requestedAt, int64_t now);
