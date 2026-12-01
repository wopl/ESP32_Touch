// #############################################################################
// ##                                                                         ##
// ## indoor_data_test.cpp                     (c) Wolfram Plettscher 12/2026 ##
// ##                                                                         ##
// #############################################################################

#include "../main/WeatherDesign/IndoorData.hpp"

#include <cassert>

int main()
{
    IndoorTemperature value;
    const char* response =
        R"({"Arg":"office measured-temp","Results":[{"Name":"office","Internals":{},)"
        R"("Readings":{"measured-temp":{"Value":"22.3","Time":"2026-11-30 16:26:30"}},)"
        R"("Attributes":{}}],"totalResultsReturned":1})";
    assert(parseFhemTemperature(response, value));
    assert(value.available && value.value > 22.29f && value.value < 22.31f);
    assert(parseFhemTemperature(R"({"Results":[{"Readings":{"temperature":{"Value":-3.5}}}]})",
                                value));
    assert(value.available && value.value == -3.5f);
    const char* invalid[] = {
        "",
        "{}",
        R"({"Results":[]})",
        R"({"Results":[{"Readings":{}}]})",
        R"({"Results":[{"Readings":{"temp":{"Value":"22"},"humidity":{"Value":"50"}}}]})",
        R"({"Results":[{"Readings":{"temp":{"Value":"NaN"}}}]})",
        R"({"Results":[{"Readings":{"temp":{"Value":"22 degrees"}}}]})",
        R"({"Results":[{"Readings":{"temp":{"Value":null}}}]})",
        R"({"Results":[{"Readings":{"temp":{"Value":"1"}}}]} trailing)",
    };
    for (const char* json : invalid) {
        assert(!parseFhemTemperature(json, value));
    }
}
