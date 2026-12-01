// #############################################################################
// ##                                                                         ##
// ## secret_dummy.h                           (c) Wolfram Plettscher 11/2026 ##
// ##                                                                         ##
// #############################################################################

#pragma once

// Keep these declarations in sync with secret.h. Copy this file to secret.h and replace the values.
constexpr const char* FHEM_SLEEP_URL = "";
constexpr const char* FHEM_OFFICE_URL = "";
constexpr const char* FHEM_LIVING_URL = "";
constexpr const char* WEATHER_ARTWORK_URL = "";
constexpr const char* WIFI_SSID = "dummy-ssid";
constexpr const char* WIFI_PASSWORD = "dummy-password";

// MOBOTIX cameras: IP address, host name, or full image URL. Empty = not configured.
constexpr const char* MOBOTIX_Q24_HOST = "";
constexpr const char* MOBOTIX_T24_HOST = "";
// Per-camera user with image access (HTTP Basic). Use dedicated users with minimal rights.
constexpr const char* MOBOTIX_Q24_USER = "";
constexpr const char* MOBOTIX_Q24_PASSWORD = "";
constexpr const char* MOBOTIX_T24_USER = "";
constexpr const char* MOBOTIX_T24_PASSWORD = "";
