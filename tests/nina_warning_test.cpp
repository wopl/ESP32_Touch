#include "../main/NinaWarningData.hpp"

#include <cassert>
#include <cstring>

int main()
{
    NinaWarningSummary summaries[NINA_WARNING_MAX_PER_REGION];
    std::size_t count = 0;
    const char* dashboard =
        R"([{"id":"alert-1","payload":{"version":2,"data":{"msgType":"Alert","valid":true}},)"
        R"("i18nTitle":{"de":"Starkregen in Overath"}}])";
    assert(parseNinaDashboard(dashboard, summaries, NINA_WARNING_MAX_PER_REGION, count));
    assert(count == 1);
    assert(std::strcmp(summaries[0].id, "alert-1") == 0);
    assert(std::strcmp(summaries[0].title, "Starkregen in Overath") == 0);
    assert(summaries[0].version == 2 && summaries[0].valid);
    const char* headlineFallback =
        R"([{"id":"alert-2","payload":{"version":1,"data":{"msgType":"Update",)"
        R"("headline":"Warnung in Lohmar","valid":true}},"i18nTitle":{}}])";
    assert(parseNinaDashboard(headlineFallback, summaries,
                              NINA_WARNING_MAX_PER_REGION, count));
    assert(count == 1);
    assert(std::strcmp(summaries[0].title, "Warnung in Lohmar") == 0);

    assert(parseNinaDashboard("[]", summaries, NINA_WARNING_MAX_PER_REGION, count));
    assert(count == 0);
    assert(!parseNinaDashboard("[", summaries, NINA_WARNING_MAX_PER_REGION, count));

    NinaWarningDetails details;
    const char* detail =
        R"({"status":"Actual","msgType":"Alert","info":[{"language":"de",)"
        R"("area":[{"areaDesc":"Overath"}]},{"language":"de-LS",)"
        R"("area":[{"areaDesc":"Nordrhein-Westfalen"}]}]})";
    assert(parseNinaWarningDetails(detail, details));
    assert(details.active);
    assert(std::strcmp(details.areaDescription, "Overath") == 0);
    assert(parseNinaWarningDetails(
        R"({"status":"Actual","msgType":"Cancel","info":[{"language":"de","area":[]}]})",
        details));
    assert(!details.active);
    assert(!parseNinaWarningDetails("{}", details));
    assert(!parseNinaWarningDetails(
        R"({"status":"Actual","msgType":"Alert","info":[{"language":"de","area":[null]}]})",
        details));

    assert(ninaWarningLocationMask("Overath", "", NINA_RBK_LOCATIONS) ==
           NINA_LOCATION_OVERATH);
    assert(ninaWarningLocationMask("Rheinisch-Bergischer Kreis", "",
                                   NINA_RBK_LOCATIONS) == NINA_RBK_LOCATIONS);
    assert(ninaWarningLocationMask("Bergisch Gladbach", "", NINA_RBK_LOCATIONS) == 0);
    assert(ninaWarningLocationMask("Rheinisch-Bergischer Kreis, Bergisch Gladbach", "",
                                   NINA_RBK_LOCATIONS) == 0);
    assert(ninaWarningLocationMask("Rhein-Sieg-Kreis", "",
                                   NINA_RBK_LOCATIONS) == 0);
    assert(ninaWarningLocationMask("Lohmar", "", NINA_LOCATION_LOHMAR) ==
           NINA_LOCATION_LOHMAR);
    assert(ninaWarningLocationMask("", "Starkregen in Overath", NINA_RBK_LOCATIONS) ==
           NINA_LOCATION_OVERATH);
    assert(ninaWarningLocationMask("", "Amtliche Unwetterwarnung",
                                   NINA_RBK_LOCATIONS) == 0);

    NinaWarningRegionSnapshot rbk = {};
    NinaWarningRegionSnapshot rsk = {};
    std::strcpy(rbk.items[0].id, "shared");
    std::strcpy(rbk.items[0].title, "Unwetter");
    rbk.items[0].locations = NINA_LOCATION_OVERATH;
    rbk.count = 1;
    std::strcpy(rsk.items[0].id, "shared");
    std::strcpy(rsk.items[0].title, "Unwetter");
    rsk.items[0].locations = NINA_LOCATION_LOHMAR;
    rsk.count = 1;
    std::strcpy(rbk.items[1].id, "town-target");
    std::strcpy(rbk.items[1].title, "Brand");
    rbk.count = 2;
    std::strcpy(rsk.items[1].id, "town-target");
    std::strcpy(rsk.items[1].title, "Brand");
    rsk.items[1].locations = NINA_LOCATION_LOHMAR;
    rsk.count = 2;
    char ticker[NINA_WARNING_TEXT_CAPACITY] = {};
    assert(buildNinaWarningText(rbk, rsk, ticker, sizeof(ticker)));
    assert(std::strcmp(ticker,
                       "NINA-Warnung: Overath/Lohmar: Unwetter | Lohmar: Brand") == 0);
    assert(!buildNinaWarningText(rbk, rsk, ticker, 8));
}
