#include "NinaWarningData.hpp"

#include <cctype>
#include <cstring>

#include "cJSON.h"

namespace {
bool copyJsonString(const cJSON* value, char* output, std::size_t capacity,
                    bool required = true)
{
    output[0] = '\0';
    if (!cJSON_IsString(value) || value->valuestring == nullptr) {
        return !required;
    }

    const std::size_t length = std::strlen(value->valuestring);
    if (length >= capacity) {
        return false;
    }
    std::memcpy(output, value->valuestring, length + 1);
    return true;
}

bool contains(const char* text, const char* value)
{
    return text != nullptr && value != nullptr && std::strstr(text, value) != nullptr;
}

bool equalsTrimmedAsciiCaseInsensitive(const char* text, const char* expected)
{
    while (std::isspace(static_cast<unsigned char>(*text)) != 0) {
        ++text;
    }
    std::size_t length = std::strlen(text);
    while (length > 0 &&
           std::isspace(static_cast<unsigned char>(text[length - 1])) != 0) {
        --length;
    }
    if (length != std::strlen(expected)) {
        return false;
    }
    for (std::size_t index = 0; index < length; ++index) {
        if (std::tolower(static_cast<unsigned char>(text[index])) !=
            std::tolower(static_cast<unsigned char>(expected[index]))) {
            return false;
        }
    }
    return true;
}

bool append(char* output, std::size_t capacity, std::size_t& used, const char* text)
{
    const std::size_t length = std::strlen(text);
    if (length >= capacity - used) {
        return false;
    }
    std::memcpy(output + used, text, length);
    used += length;
    output[used] = '\0';
    return true;
}

bool isFirstOccurrence(const NinaWarningRegionSnapshot& rbk,
                       const NinaWarningRegionSnapshot& rsk,
                       std::size_t regionIndex, std::size_t itemIndex,
                       const NinaWarningItem& item)
{
    const NinaWarningRegionSnapshot* regions[] = {&rbk, &rsk};
    for (std::size_t region = 0; region <= regionIndex; ++region) {
        const std::size_t limit = region == regionIndex ? itemIndex : regions[region]->count;
        for (std::size_t index = 0; index < limit; ++index) {
            if (regions[region]->items[index].locations != 0 &&
                std::strcmp(regions[region]->items[index].id, item.id) == 0) {
                return false;
            }
        }
    }
    return true;
}

uint8_t mergedLocations(const NinaWarningRegionSnapshot& rbk,
                        const NinaWarningRegionSnapshot& rsk, const char* id)
{
    uint8_t locations = 0;
    const NinaWarningRegionSnapshot* regions[] = {&rbk, &rsk};
    for (const NinaWarningRegionSnapshot* region : regions) {
        for (std::size_t index = 0; index < region->count; ++index) {
            if (std::strcmp(region->items[index].id, id) == 0) {
                locations |= region->items[index].locations;
            }
        }
    }
    return locations;
}

bool appendLocations(char* output, std::size_t capacity, std::size_t& used,
                     uint8_t locations)
{
    bool hasPrevious = false;
    const struct {
        uint8_t mask;
        const char* name;
    } names[] = {
        {NINA_LOCATION_OVERATH, "Overath"},
        {NINA_LOCATION_ROESRATH, "Rösrath"},
        {NINA_LOCATION_LOHMAR, "Lohmar"},
    };
    for (const auto& entry : names) {
        if ((locations & entry.mask) == 0) {
            continue;
        }
        if ((hasPrevious && !append(output, capacity, used, "/")) ||
            !append(output, capacity, used, entry.name)) {
            return false;
        }
        hasPrevious = true;
    }
    return hasPrevious;
}
}

bool parseNinaDashboard(const char* json, NinaWarningSummary* summaries,
                        std::size_t capacity, std::size_t& count)
{
    count = 0;
    if (json == nullptr || summaries == nullptr || capacity == 0) {
        return false;
    }
    cJSON* root = cJSON_ParseWithOpts(json, nullptr, true);
    if (root == nullptr || !cJSON_IsArray(root)) {
        cJSON_Delete(root);
        return false;
    }

    const int itemCount = cJSON_GetArraySize(root);
    if (itemCount < 0 || static_cast<std::size_t>(itemCount) > capacity) {
        cJSON_Delete(root);
        return false;
    }

    bool valid = true;
    for (int index = 0; index < itemCount; ++index) {
        const cJSON* item = cJSON_GetArrayItem(root, index);
        if (!cJSON_IsObject(item)) {
            valid = false;
            break;
        }
        const cJSON* payload = cJSON_GetObjectItemCaseSensitive(item, "payload");
        if (!cJSON_IsObject(payload)) {
            valid = false;
            break;
        }
        const cJSON* data = cJSON_GetObjectItemCaseSensitive(payload, "data");
        if (!cJSON_IsObject(data)) {
            valid = false;
            break;
        }
        const cJSON* version = cJSON_GetObjectItemCaseSensitive(payload, "version");
        const cJSON* titleSet = cJSON_GetObjectItemCaseSensitive(item, "i18nTitle");
        const cJSON* title = cJSON_IsObject(titleSet)
                                 ? cJSON_GetObjectItemCaseSensitive(titleSet, "de")
                                 : nullptr;
        if (!cJSON_IsString(title) || title->valuestring == nullptr ||
            title->valuestring[0] == '\0') {
            title = cJSON_GetObjectItemCaseSensitive(data, "headline");
        }
        const cJSON* messageType = cJSON_GetObjectItemCaseSensitive(data, "msgType");
        const cJSON* isValid = cJSON_GetObjectItemCaseSensitive(data, "valid");
        NinaWarningSummary& summary = summaries[index];

        if (!cJSON_IsNumber(version) ||
            !copyJsonString(cJSON_GetObjectItemCaseSensitive(item, "id"),
                            summary.id, sizeof(summary.id)) ||
            !copyJsonString(title, summary.title, sizeof(summary.title)) ||
            !copyJsonString(messageType, summary.messageType, sizeof(summary.messageType))) {
            valid = false;
            break;
        }
        if (summary.title[0] == '\0') {
            valid = false;
            break;
        }
        if (version->valuedouble < 0 || version->valuedouble > 4294967295.0) {
            valid = false;
            break;
        }
        summary.version = static_cast<uint32_t>(version->valuedouble);
        summary.valid = !cJSON_IsFalse(isValid);
        ++count;
    }

    cJSON_Delete(root);
    return valid;
}

bool parseNinaWarningDetails(const char* json, NinaWarningDetails& details)
{
    details = {};
    if (json == nullptr) {
        return false;
    }
    cJSON* root = cJSON_ParseWithOpts(json, nullptr, true);
    if (root == nullptr || !cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return false;
    }

    char status[16] = {};
    char messageType[16] = {};
    const bool headerValid =
        copyJsonString(cJSON_GetObjectItemCaseSensitive(root, "status"),
                       status, sizeof(status)) &&
        copyJsonString(cJSON_GetObjectItemCaseSensitive(root, "msgType"),
                       messageType, sizeof(messageType));
    const cJSON* information = cJSON_GetObjectItemCaseSensitive(root, "info");
    if (!headerValid || !cJSON_IsArray(information) || cJSON_GetArraySize(information) == 0) {
        cJSON_Delete(root);
        return false;
    }

    const cJSON* selectedInfo = nullptr;
    for (int index = 0; index < cJSON_GetArraySize(information); ++index) {
        const cJSON* info = cJSON_GetArrayItem(information, index);
        if (!cJSON_IsObject(info)) {
            continue;
        }
        const cJSON* language = cJSON_GetObjectItemCaseSensitive(info, "language");
        if (cJSON_IsString(language) && language->valuestring != nullptr) {
            if (selectedInfo == nullptr) {
                selectedInfo = info;
            }
            if (std::strcmp(language->valuestring, "de") == 0) {
                selectedInfo = info;
                break;
            }
        }
    }
    if (selectedInfo == nullptr) {
        cJSON_Delete(root);
        return false;
    }
    const cJSON* areas = cJSON_GetObjectItemCaseSensitive(selectedInfo, "area");
    if (!cJSON_IsArray(areas)) {
        cJSON_Delete(root);
        return false;
    }

    std::size_t used = 0;
    for (int index = 0; index < cJSON_GetArraySize(areas); ++index) {
        char area[NINA_WARNING_AREA_CAPACITY] = {};
        const cJSON* areaObject = cJSON_GetArrayItem(areas, index);
        if (!cJSON_IsObject(areaObject)) {
            cJSON_Delete(root);
            return false;
        }
        if (!copyJsonString(cJSON_GetObjectItemCaseSensitive(areaObject, "areaDesc"),
                            area, sizeof(area), false)) {
            cJSON_Delete(root);
            return false;
        }
        if (area[0] != '\0' &&
            ((used != 0 && !append(details.areaDescription,
                                   sizeof(details.areaDescription), used, "; ")) ||
             !append(details.areaDescription, sizeof(details.areaDescription), used, area))) {
            cJSON_Delete(root);
            return false;
        }
    }

    details.active = std::strcmp(status, "Actual") == 0 &&
                     std::strcmp(messageType, "Cancel") != 0;
    cJSON_Delete(root);
    return true;
}

uint8_t ninaWarningLocationMask(const char* areaDescription, const char* title,
                                uint8_t queriedRegionLocations)
{
    if (areaDescription == nullptr || title == nullptr) {
        return 0;
    }

    uint8_t locations = 0;
    if (contains(areaDescription, "Overath") || contains(areaDescription, "overath")) {
        locations |= NINA_LOCATION_OVERATH;
    }
    if (contains(areaDescription, "Rösrath") || contains(areaDescription, "rösrath") ||
        contains(areaDescription, "RÖSRATH") || contains(areaDescription, "Roesrath") ||
        contains(areaDescription, "roesrath") || contains(areaDescription, "ROESRATH")) {
        locations |= NINA_LOCATION_ROESRATH;
    }
    if (contains(areaDescription, "Lohmar") || contains(areaDescription, "lohmar")) {
        locations |= NINA_LOCATION_LOHMAR;
    }
    if (locations != 0) {
        return locations & queriedRegionLocations;
    }

    const bool isRbkArea =
        queriedRegionLocations == NINA_RBK_LOCATIONS &&
        (equalsTrimmedAsciiCaseInsensitive(areaDescription, "Rheinisch-Bergischer Kreis") ||
         equalsTrimmedAsciiCaseInsensitive(areaDescription, "Rheinisch-Bergischen Kreis"));
    const bool isRskArea =
        queriedRegionLocations == NINA_LOCATION_LOHMAR &&
        equalsTrimmedAsciiCaseInsensitive(areaDescription, "Rhein-Sieg-Kreis");
    const bool isDistrictWideArea =
        equalsTrimmedAsciiCaseInsensitive(areaDescription, "Nordrhein-Westfalen") ||
        equalsTrimmedAsciiCaseInsensitive(areaDescription, "NRW") ||
        equalsTrimmedAsciiCaseInsensitive(areaDescription, "Kreisgebiet") ||
        equalsTrimmedAsciiCaseInsensitive(areaDescription, "Gesamtes Kreisgebiet");
    if (isRbkArea || isRskArea || isDistrictWideArea) {
        return queriedRegionLocations;
    }
    if (areaDescription[0] == '\0') {
        if (contains(title, "Overath") || contains(title, "overath")) {
            locations |= NINA_LOCATION_OVERATH;
        }
        if (contains(title, "Rösrath") || contains(title, "rösrath") ||
            contains(title, "Roesrath") || contains(title, "roesrath")) {
            locations |= NINA_LOCATION_ROESRATH;
        }
        if (contains(title, "Lohmar") || contains(title, "lohmar")) {
            locations |= NINA_LOCATION_LOHMAR;
        }
        return locations & queriedRegionLocations;
    }
    return 0;
}

bool buildNinaWarningText(const NinaWarningRegionSnapshot& rbk,
                          const NinaWarningRegionSnapshot& rsk,
                          char* output, std::size_t capacity)
{
    if (output == nullptr || capacity == 0 ||
        rbk.count > NINA_WARNING_MAX_PER_REGION ||
        rsk.count > NINA_WARNING_MAX_PER_REGION) {
        return false;
    }

    output[0] = '\0';
    std::size_t used = 0;
    const NinaWarningRegionSnapshot* regions[] = {&rbk, &rsk};
    for (std::size_t regionIndex = 0; regionIndex < 2; ++regionIndex) {
        const NinaWarningRegionSnapshot& region = *regions[regionIndex];
        for (std::size_t itemIndex = 0; itemIndex < region.count; ++itemIndex) {
            const NinaWarningItem& item = region.items[itemIndex];
            if (item.locations == 0 ||
                !isFirstOccurrence(rbk, rsk, regionIndex, itemIndex, item)) {
                continue;
            }
            if ((used != 0 && !append(output, capacity, used, " | ")) ||
                (used == 0 && !append(output, capacity, used, "NINA-Warnung: ")) ||
                !appendLocations(output, capacity, used,
                                 mergedLocations(rbk, rsk, item.id)) ||
                !append(output, capacity, used, ": ") ||
                !append(output, capacity, used, item.title)) {
                return false;
            }
        }
    }
    return true;
}
