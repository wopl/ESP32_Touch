#pragma once

#include <cstddef>
#include <cstdint>

constexpr std::size_t NINA_WARNING_TEXT_CAPACITY = 6144;
constexpr std::size_t NINA_WARNING_ID_CAPACITY = 128;
constexpr std::size_t NINA_WARNING_TITLE_CAPACITY = 256;
constexpr std::size_t NINA_WARNING_AREA_CAPACITY = 768;
constexpr std::size_t NINA_WARNING_MAX_PER_REGION = 8;

constexpr uint8_t NINA_LOCATION_OVERATH = 0x01;
constexpr uint8_t NINA_LOCATION_ROESRATH = 0x02;
constexpr uint8_t NINA_LOCATION_LOHMAR = 0x04;
constexpr uint8_t NINA_RBK_LOCATIONS = NINA_LOCATION_OVERATH | NINA_LOCATION_ROESRATH;

struct NinaWarningSummary {
    char id[NINA_WARNING_ID_CAPACITY] = {};
    char title[NINA_WARNING_TITLE_CAPACITY] = {};
    char messageType[16] = {};
    uint32_t version = 0;
    bool valid = true;
};

struct NinaWarningDetails {
    char areaDescription[NINA_WARNING_AREA_CAPACITY] = {};
    bool active = false;
};

struct NinaWarningItem {
    char id[NINA_WARNING_ID_CAPACITY] = {};
    char title[NINA_WARNING_TITLE_CAPACITY] = {};
    uint32_t version = 0;
    uint8_t locations = 0;
};

struct NinaWarningRegionSnapshot {
    NinaWarningItem items[NINA_WARNING_MAX_PER_REGION] = {};
    std::size_t count = 0;
};

bool parseNinaDashboard(const char* json, NinaWarningSummary* summaries,
                        std::size_t capacity, std::size_t& count);
bool parseNinaWarningDetails(const char* json, NinaWarningDetails& details);
uint8_t ninaWarningLocationMask(const char* areaDescription, const char* title,
                                uint8_t queriedRegionLocations);
bool buildNinaWarningText(const NinaWarningRegionSnapshot& rbk,
                          const NinaWarningRegionSnapshot& rsk,
                          char* output, std::size_t capacity);
