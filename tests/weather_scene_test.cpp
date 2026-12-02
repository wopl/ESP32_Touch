// #############################################################################
// ##                                                                         ##
// ## weather_scene_test.cpp                   (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "../main/WeatherDesign/WeatherData.hpp"
#include "../main/WeatherDesign/WeatherScene.hpp"

#include <cassert>
#include <cstring>
#include <fstream>
#include <string>

namespace {
WeatherData parse(const char* code)
{
    const std::string csv =
        "date;time;dry_bulb_temperature_at_2_meter_above_ground;relative_humidity;"
        "mean_wind_speed_during last_10_min_at_10_meters_above_ground;"
        "dew_point_temperature_at_2_meter_above_ground;cloud_cover_total;"
        "precipitation_amount_last_hour;present_weather\n"
        "units\nnames\n30.11.26;11:00;4,2;87;20;2,2;88;0;" +
        std::string(code) + "\n";
    std::string input = csv;
    WeatherData weather;
    assert(parseDwdObservation(&input[0], weather));
    assert(weather.temperature.available && weather.temperature.value > 4.1f);
    return weather;
}

bool daylightAt(int dayOfYear, int hour, int minute)
{
    std::tm utc = {};
    utc.tm_yday = dayOfYear;
    utc.tm_hour = hour;
    utc.tm_min = minute;
    return isDaylight(utc);
}
}

int main()
{
    const WeatherCondition expected[] = {
        WeatherCondition::unavailable, WeatherCondition::clear,
        WeatherCondition::partlyCloudy, WeatherCondition::partlyCloudy,
        WeatherCondition::overcast, WeatherCondition::fog, WeatherCondition::fog,
        WeatherCondition::rain, WeatherCondition::rain, WeatherCondition::rain,
        WeatherCondition::snow, WeatherCondition::snow, WeatherCondition::snow,
        WeatherCondition::snow, WeatherCondition::snow, WeatherCondition::snow,
        WeatherCondition::snow, WeatherCondition::hail, WeatherCondition::rain,
        WeatherCondition::rain, WeatherCondition::snow, WeatherCondition::snow,
        WeatherCondition::snow, WeatherCondition::snow, WeatherCondition::snow,
        WeatherCondition::snow, WeatherCondition::thunderstorm,
        WeatherCondition::thunderstorm, WeatherCondition::thunderstorm,
        WeatherCondition::thunderstorm, WeatherCondition::thunderstorm,
        WeatherCondition::overcast,
    };
    for (int code = 0; code <= 31; ++code) {
        WeatherData weather = parse(std::to_string(code).c_str());
        assert(weatherCondition(weather) == expected[code]);
    }
    assert(weatherCondition(parse("255")) == WeatherCondition::unavailable);
    assert(parse("17").presentWeather.value == 17);
    for (const char* invalid : {"17,5", "bad", "-1", "256"}) {
        const WeatherData weather = parse(invalid);
        assert(weather.invalidPresentWeather);
        assert(weatherCondition(weather) == WeatherCondition::unavailable);
    }
    WeatherData missing = parse("---");
    assert(!missing.invalidPresentWeather);
    assert(weatherCondition(missing) == WeatherCondition::overcast);
    missing.cloudCover = {24, true};
    assert(weatherCondition(missing) == WeatherCondition::clear);
    missing.cloudCover.value = 25;
    assert(weatherCondition(missing) == WeatherCondition::partlyCloudy);
    missing.cloudCover.value = 85;
    assert(weatherCondition(missing) == WeatherCondition::overcast);
    missing.cloudCover.available = false;
    assert(weatherCondition(missing) == WeatherCondition::unavailable);
    assert(std::strcmp(weatherConditionLabel(WeatherCondition::rain), "Regen") == 0);
    assert(std::strcmp(weatherConditionLabel(WeatherCondition::snow), "Schnee") == 0);
    assert(std::strcmp(weatherConditionLabel(WeatherCondition::hail), "Hagel") == 0);
    assert(std::strcmp(weatherConditionLabel(WeatherCondition::fog), "Nebel") == 0);

    char filename[80];
    for (unsigned design = 0; design < 2; ++design) {
        for (int condition = 0; condition < 9; ++condition) {
            for (int day = 0; day < 2; ++day) {
                const int key = weatherSceneKey(design, static_cast<WeatherCondition>(condition), day);
                assert(weatherSceneFilename(key, filename, sizeof(filename)));
                const std::string path = std::string("main\\WeatherDesign\\Artwork\\Raw\\") + filename;
                std::ifstream image(path, std::ios::binary | std::ios::ate);
                assert(image.good());
                assert(image.tellg() == 480 * 480 * 2);
            }
        }
    }
    assert(weatherSceneFilename(weatherSceneKey(0, WeatherCondition::overcast, true),
                                filename, sizeof(filename)));
    assert(std::strcmp(filename, "weather_background_1_overcast.bin") == 0);
    assert(!weatherSceneFilename(-1, filename, sizeof(filename)));
    assert(!weatherSceneFilename(0, filename, 2));
    assert(weatherSceneKey(2, WeatherCondition::clear, true) == -1);
    assert(weatherSceneKey(0, WeatherCondition::unavailable, true) == -1);

    constexpr int64_t start = 1000000;
    constexpr int64_t twoMinutes = 120LL * 1000000;
    assert(keepWeatherArtwork(18, 1, 20, 1, start, start + twoMinutes - 1));
    assert(!keepWeatherArtwork(18, 1, 20, 1, start, start + twoMinutes));
    assert(keepWeatherArtwork(18, 1, 18, 1, start, start + twoMinutes));
    assert(!keepWeatherArtwork(-1, 1, 20, 1, start, start));
    assert(!keepWeatherArtwork(18, 1, -1, 1, start, start));
    assert(!keepWeatherArtwork(18, 1, 0, 0, start, start));

    // Cologne reference, 21 June 2026: 03:17 and 19:50 UTC (CEST minus two hours).
    assert(!daylightAt(171, 3, 5));
    assert(daylightAt(171, 3, 30));
    assert(daylightAt(171, 19, 40));
    assert(!daylightAt(171, 20, 0));
    // Cologne reference, 21 December 2026: 07:32 and 15:27 UTC (CET minus one hour).
    assert(!daylightAt(354, 7, 20));
    assert(daylightAt(354, 7, 45));
    assert(daylightAt(354, 15, 15));
    assert(!daylightAt(354, 15, 40));
}
