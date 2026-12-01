// #############################################################################
// ##                                                                         ##
// ## WeatherData.cpp                          (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "WeatherData.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
constexpr int MAX_FIELDS = 64;

int split(char* text, char delimiter, char** fields, int capacity)
{
    int count = 0;
    if (text == nullptr || capacity == 0) {
        return 0;
    }
    fields[count++] = text;
    for (char* p = text; *p != '\0'; ++p) {
        if (*p == delimiter) {
            *p = '\0';
            if (count == capacity) {
                return -1;
            }
            fields[count++] = p + 1;
        }
    }
    return count;
}

bool readValue(const char* text, float minimum, float maximum, WeatherValue& value)
{
    value = {};
    if (std::strcmp(text, "---") == 0 || *text == '\0') {
        return true;
    }
    char number[32] = {};
    const std::size_t length = std::strlen(text);
    if (length >= sizeof(number)) {
        return false;
    }
    std::memcpy(number, text, length + 1);
    for (char* p = number; *p != '\0'; ++p) {
        if (*p == ',') {
            *p = '.';
        }
    }
    char* end = nullptr;
    const float parsed = std::strtof(number, &end);
    if (end == number || *end != '\0' || !std::isfinite(parsed) ||
        parsed < minimum || parsed > maximum) {
        return false;
    }
    value = {parsed, true};
    return true;
}

int fieldIndex(char** fields, int count, const char* name)
{
    for (int i = 0; i < count; ++i) {
        if (std::strcmp(fields[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

std::time_t utcTime(int year, int month, int day, int hour, int minute)
{
    static constexpr int daysPerMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year < 2000 || year > 2099 || month < 1 || month > 12 || hour < 0 ||
        hour > 23 || minute < 0 || minute > 59) {
        return 0;
    }
    const bool leap = year % 4 == 0;
    const int maxDay = daysPerMonth[month - 1] + (month == 2 && leap ? 1 : 0);
    if (day < 1 || day > maxDay) {
        return 0;
    }
    int days = 0;
    for (int y = 1970; y < year; ++y) {
        days += 365 + (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0) ? 1 : 0);
    }
    for (int m = 1; m < month; ++m) {
        days += daysPerMonth[m - 1] + (m == 2 && leap ? 1 : 0);
    }
    days += day - 1;
    return static_cast<std::time_t>(days) * 86400 + hour * 3600 + minute * 60;
}
}

bool parseDwdObservation(char* csv, WeatherData& result)
{
    if (csv == nullptr) {
        return false;
    }
    char* lines[4] = {csv};
    for (int i = 1; i < 4; ++i) {
        char* end = std::strchr(lines[i - 1], '\n');
        if (end == nullptr) {
            return false;
        }
        *end = '\0';
        lines[i] = end + 1;
    }
    char* rowEnd = std::strchr(lines[3], '\n');
    if (rowEnd != nullptr) {
        *rowEnd = '\0';
    }
    for (int i = 0; i < 4; ++i) {
        const std::size_t len = std::strlen(lines[i]);
        if (len > 0 && lines[i][len - 1] == '\r') {
            lines[i][len - 1] = '\0';
        }
    }
    char* names[MAX_FIELDS] = {};
    char* values[MAX_FIELDS] = {};
    const int nameCount = split(lines[0], ';', names, MAX_FIELDS);
    const int valueCount = split(lines[3], ';', values, MAX_FIELDS);
    if (nameCount < 2 || valueCount != nameCount) {
        return false;
    }
    WeatherData parsed;
    int day = 0, month = 0, year = 0, hour = 0, minute = 0;
    char extra = 0;
    if (std::sscanf(values[0], "%d.%d.%d%c", &day, &month, &year, &extra) != 3 ||
        std::sscanf(values[1], "%d:%d%c", &hour, &minute, &extra) != 2) {
        return false;
    }
    parsed.observedAt = utcTime(year + 2000, month, day, hour, minute);
    if (parsed.observedAt == 0) {
        return false;
    }
    struct Field {
        const char* name;
        float min;
        float max;
        WeatherValue* value;
    };
    const Field fields[] = {
        {"dry_bulb_temperature_at_2_meter_above_ground", -80, 60, &parsed.temperature},
        {"relative_humidity", 0, 100, &parsed.humidity},
        {"mean_wind_speed_during last_10_min_at_10_meters_above_ground", 0, 400, &parsed.wind},
        {"dew_point_temperature_at_2_meter_above_ground", -80, 60, &parsed.dewPoint},
        {"cloud_cover_total", 0, 100, &parsed.cloudCover},
        {"precipitation_amount_last_hour", 0, 500, &parsed.precipitation},
    };
    for (const Field& field : fields) {
        const int index = fieldIndex(names, nameCount, field.name);
        if (index < 0 || !readValue(values[index], field.min, field.max, *field.value)) {
            return false;
        }
    }
    const int weatherIndex = fieldIndex(names, nameCount, "present_weather");
    if (weatherIndex >= 0 &&
        (!readValue(values[weatherIndex], 0, 255, parsed.presentWeather) ||
         (parsed.presentWeather.available &&
          std::floor(parsed.presentWeather.value) != parsed.presentWeather.value))) {
        parsed.presentWeather = {};
        parsed.invalidPresentWeather = true;
    }
    if (!parsed.temperature.available) {
        return false;
    }
    result = parsed;
    return true;
}
