#pragma once

#include <cstddef>
#include <ctime>

#include "WeatherData.hpp"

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
bool isDaylight(const std::tm& utc);
int weatherSceneKey(unsigned design, WeatherCondition condition, bool daylight);
bool weatherSceneFilename(int scene, char* buffer, std::size_t size);
