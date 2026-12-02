// #############################################################################
// ##                                                                         ##
// ## WeatherScene.cpp                         (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "WeatherScene.hpp"

#include <cmath>
#include <cstdio>

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double LATITUDE = 50.84 * PI / 180.0;
constexpr double LONGITUDE = 7.21;
constexpr int CONDITIONS = 9;
constexpr int64_t ARTWORK_GRACE_PERIOD_US = 120LL * 1000000;
constexpr const char* NAMES[] = {
    "clear", "partly_cloudy", "overcast", "fog",
    "rain", "showers", "snow", "thunderstorm", "hail",
};
}

WeatherCondition weatherCondition(const WeatherData& weather)
{
    if (weather.invalidPresentWeather) {
        return WeatherCondition::unavailable;
    }
    if (weather.presentWeather.available) {
        const float raw = weather.presentWeather.value;
        if (!std::isfinite(raw) || raw < 0 || raw > 255 || std::floor(raw) != raw) {
            return WeatherCondition::unavailable;
        }
        const int code = static_cast<int>(raw);
        if (code == 1) return WeatherCondition::clear;
        if (code >= 2 && code <= 3) return WeatherCondition::partlyCloudy;
        if (code == 4 || code == 31) return WeatherCondition::overcast;
        if (code >= 5 && code <= 6) return WeatherCondition::fog;
        if ((code >= 7 && code <= 9) || (code >= 18 && code <= 19)) {
            return WeatherCondition::rain;
        }
        if ((code >= 10 && code <= 16) || (code >= 20 && code <= 25)) {
            return WeatherCondition::snow;
        }
        if (code == 17) return WeatherCondition::hail;
        if (code >= 26 && code <= 30) return WeatherCondition::thunderstorm;
        return WeatherCondition::unavailable;
    }
    if (!weather.cloudCover.available || !std::isfinite(weather.cloudCover.value) ||
        weather.cloudCover.value < 0 || weather.cloudCover.value > 100) {
        return WeatherCondition::unavailable;
    }
    if (weather.cloudCover.value < 25) return WeatherCondition::clear;
    if (weather.cloudCover.value < 85) return WeatherCondition::partlyCloudy;
    return WeatherCondition::overcast;
}

const char* weatherConditionLabel(WeatherCondition condition)
{
    switch (condition) {
    case WeatherCondition::clear: return "Klar";
    case WeatherCondition::partlyCloudy: return "Wolkig";
    case WeatherCondition::overcast: return "Bedeckt";
    case WeatherCondition::fog: return "Nebel";
    case WeatherCondition::rain: return "Regen";
    case WeatherCondition::showers: return "Schauer";
    case WeatherCondition::snow: return "Schnee";
    case WeatherCondition::thunderstorm: return "Gewitter";
    case WeatherCondition::hail: return "Hagel";
    case WeatherCondition::unavailable: return "Keine Daten";
    }
    return "Keine Daten";
}

bool isDaylight(const std::tm& utc)
{
    const double hour = utc.tm_hour + utc.tm_min / 60.0 + utc.tm_sec / 3600.0;
    const double gamma = 2 * PI / 365.0 * (utc.tm_yday + (hour - 12) / 24.0);
    const double equation = 229.18 * (0.000075 + 0.001868 * std::cos(gamma)
                            - 0.032077 * std::sin(gamma) - 0.014615 * std::cos(2 * gamma)
                            - 0.040849 * std::sin(2 * gamma));
    const double declination = 0.006918 - 0.399912 * std::cos(gamma)
                               + 0.070257 * std::sin(gamma) - 0.006758 * std::cos(2 * gamma)
                               + 0.000907 * std::sin(2 * gamma) - 0.002697 * std::cos(3 * gamma)
                               + 0.00148 * std::sin(3 * gamma);
    const double angle = (hour * 60 + equation + 4 * LONGITUDE - 720) * PI / 720;
    const double sinElevation = std::sin(LATITUDE) * std::sin(declination)
                                + std::cos(LATITUDE) * std::cos(declination) * std::cos(angle);
    return sinElevation >= std::sin(-0.833 * PI / 180);
}

int weatherSceneKey(unsigned design, WeatherCondition condition, bool daylight)
{
    const int value = static_cast<int>(condition);
    if (design >= WEATHER_DESIGN_COUNT || value < 0 || value >= CONDITIONS) {
        return -1;
    }
    return static_cast<int>(design) * CONDITIONS * 2 + value * 2 + (daylight ? 0 : 1);
}

bool weatherSceneFilename(int scene, char* buffer, std::size_t size)
{
    if (scene < 0 || scene >= static_cast<int>(WEATHER_DESIGN_COUNT) * CONDITIONS * 2 ||
        buffer == nullptr || size == 0) {
        return false;
    }
    const int design = scene / (CONDITIONS * 2) == 0 ? 1 : 3;
    const int condition = (scene / 2) % CONDITIONS;
    const bool daylight = scene % 2 == 0;
    const int length = design == 1 && condition == static_cast<int>(WeatherCondition::overcast) && daylight
                       ? std::snprintf(buffer, size, "weather_background_1_overcast.bin")
                       : std::snprintf(buffer, size, "weather_background_%d_%s_%s.bin", design,
                                       NAMES[condition], daylight ? "day" : "night");
    return length >= 0 && static_cast<std::size_t>(length) < size;
}

bool keepWeatherArtwork(int displayedScene, unsigned displayedDesign, int requestedScene,
                        unsigned requestedDesign, int64_t requestedAt, int64_t now)
{
    return displayedScene >= 0 && requestedScene >= 0 && displayedDesign == requestedDesign &&
           (displayedScene == requestedScene || now - requestedAt < ARTWORK_GRACE_PERIOD_US);
}
