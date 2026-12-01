// #############################################################################
// ##                                                                         ##
// ## IndoorData.cpp                           (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "IndoorData.hpp"

#include <cmath>
#include <cstdlib>
#include <limits>
#include <memory>

#include "cJSON.h"

bool parseFhemTemperature(const char* json, IndoorTemperature& result)
{
    if (json == nullptr) {
        return false;
    }
    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> root(
        cJSON_ParseWithOpts(json, nullptr, true), &cJSON_Delete);
    if (!root || !cJSON_IsObject(root.get())) {
        return false;
    }
    const cJSON* results = cJSON_GetObjectItemCaseSensitive(root.get(), "Results");
    if (!cJSON_IsArray(results) || cJSON_GetArraySize(results) != 1) {
        return false;
    }
    const cJSON* device = cJSON_GetArrayItem(results, 0);
    const cJSON* readings = cJSON_GetObjectItemCaseSensitive(device, "Readings");
    if (!cJSON_IsObject(readings) || cJSON_GetArraySize(readings) != 1) {
        return false;
    }
    const cJSON* reading = cJSON_GetArrayItem(readings, 0);
    const cJSON* value = cJSON_GetObjectItemCaseSensitive(reading, "Value");
    double temperature = 0;
    if (cJSON_IsString(value) && value->valuestring != nullptr) {
        char* end = nullptr;
        temperature = std::strtod(value->valuestring, &end);
        if (end == value->valuestring || *end != '\0') {
            return false;
        }
    } else if (cJSON_IsNumber(value)) {
        temperature = value->valuedouble;
    } else {
        return false;
    }
    if (!std::isfinite(temperature) ||
        std::abs(temperature) > std::numeric_limits<float>::max()) {
        return false;
    }
    result = {static_cast<float>(temperature), true};
    return true;
}
