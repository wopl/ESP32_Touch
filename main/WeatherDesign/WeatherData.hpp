#pragma once

#include <ctime>

struct WeatherValue {
    float value = 0;
    bool available = false;
};

struct WeatherData {
    WeatherValue temperature;
    WeatherValue humidity;
    WeatherValue wind;
    WeatherValue dewPoint;
    WeatherValue cloudCover;
    WeatherValue precipitation;
    std::time_t observedAt = 0;
};

bool parseDwdObservation(char* csv, WeatherData& result);
