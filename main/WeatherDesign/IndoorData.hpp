// #############################################################################
// ##                                                                         ##
// ## IndoorData.hpp                           (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

#include <cstddef>

struct IndoorTemperature {
    float value = 0;
    bool available = false;
};

struct IndoorData {
    static constexpr std::size_t ROOM_COUNT = 3;
    IndoorTemperature rooms[ROOM_COUNT] = {};
};

bool parseFhemTemperature(const char* json, IndoorTemperature& result);
