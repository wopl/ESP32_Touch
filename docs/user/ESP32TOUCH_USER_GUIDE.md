# ESP32Touch User Guide (ESP-IDF + C++ + FreeRTOS)

**Status (1 December 2026):** The four-tile menu, weather dashboards, clocks,
and Q24/T24 camera snapshot support are implemented. Camera switching and the
T24 view still need visual verification on the device.

## Build and Flash

Use the [Build Guideline](../development/BUILD_GUIDELINE.md) for the only
supported build, flash, and monitor procedure.

After a successful build and flash, you should see serial output:
```
I (XXX) ESP32Touch: ESP32Touch firmware started on ESP32-S3.
I (XXX) ESP32Touch: Running on FreeRTOS with C++
```

The home menu opens Weather, Clock, Night, or CAM. In Weather,
tap the dashboard to switch between its two designs. The outdoor measurements
come from the DWD Köln/Bonn station near
Lohmar, not from a station in Lohmar itself. Observations are normally hourly;
the device checks for updates every five minutes and retries failures after
15 seconds. The displayed DWD time is the observation time. Observations over
three hours old, or unavailable measurements, are shown as `--`. A positive
precipitation amount is labelled `1h` and is the amount from the preceding
hour, not necessarily rain happening now.

The sky artwork is illustrative rather than a live photograph. Fresh DWD
present-weather codes select clear, partly cloudy, overcast, fog, rain,
snow/sleet, hail or thunderstorm scenes. The code mapping follows the
[Home Assistant DWD integration](https://github.com/hg1337/homeassistant-dwd/blob/main/custom_components/dwd/const.py);
the DWD POI code-table document was not directly accessible for verification.
There is no verified distinction between rain and showers, so the shower
artwork is not selected. Wind uses the overcast artwork as an illustration;
other unsupported codes use the neutral fallback. If the present-weather value
is missing, cloud cover alone chooses
clear below 25%, partly cloudy below 85%, or overcast otherwise; this is an
estimate, not a precipitation observation. Invalid or stale observations
use the neutral fallback. Day and night are determined from approximate solar
elevation at Lohmar, not fixed hours.

Both weather designs are preloaded from the `Raw` folder in the configured
Nextcloud share, including while other screens are open except CAM. Each scene is a
480×480 little-endian RGB565 `.bin` file (460,800 bytes), loaded directly into
its image buffer without PNG decoding. When the weather scene changes, the
previous scene remains visible for up to two minutes while the replacement
downloads; a ready replacement is displayed immediately.
After two minutes, or if no scene is available initially, a locally stored
plain blue sky keeps the dashboard and the landscape in design #3. Missing or
stale observations use the fallback immediately. Failed downloads are retried
after 15 seconds.
The outdoor measurement accents are blue below 13°C, green from 13°C through
24°C, and orange above 24°C. Indoor temperatures are fetched from the three
configured FHEM URLs once per minute, with failed requests retried after
15 seconds. Missing or invalid responses are displayed as `--`. The URLs can
temporarily point to the same device; identical URLs are requested only once.

The dashboard PNG source images are in `main/WeatherDesign/Artwork/`.
The firmware embeds the fallback images in `Embedded/`; its weather scenes
are loaded from Nextcloud. `References/` holds the original concepts
and discarded overlay. Designs #1 and #3 each have day and night scenes for
clear, partly cloudy, overcast, fog, rain, showers, snow, hail and thunderstorms.
The corresponding raw files in `main/WeatherDesign/Artwork/Raw/` belong in
the share's `Raw` folder. Files are named
`weather_background_<design>_<condition>_<day|night>.bin`, except that
design #1's daytime overcast scene is `weather_background_1_overcast.bin`.

## NINA warnings

Active NINA warnings for Overath, Rösrath, and Lohmar appear as a red,
white-text ticker at the top of every screen. The ticker repeats while at least
one matching warning is active. Its 18-pixel text scrolls at approximately
30 pixels per second and supports German umlauts. The firmware checks the
Rheinisch-Bergischer Kreis and Rhein-Sieg-Kreis dashboards once per minute and
verifies each warning's affected area before showing it. A temporary network
error keeps the last known warning; successful dashboard updates remove
cancelled or no-longer active warnings. The ticker does not intercept touch
input.
For the current display test, a clearly marked synthetic severe-weather warning
appears after 60 seconds of device uptime and clears after one minute. Disable
`TEST_WARNING_SIMULATION_ENABLED` in `main/NinaWarningService.cpp` before
production use; this simulated message is not a real NINA alert.

Clock opens the locomotive-inspired railroad clock, with a central dial, brass hands,
seconds and 24-hour sub-dials, and a date/status plaque. Tap the clock to switch
between the railroad and aviator designs; the aviator's red hand indicates UTC on
its 24-hour scale, with 6 omitted where the date window overlaps it. The aviator
background and rotating hand artwork are derived from the selected reference.
The original aviator background is retained alongside the warmer display version.
Night opens the bedside clock at 100% brightness. Drag up or down to
continuously adjust the backlight between 1% and 100%. A 200-pixel drag covers
the full range. The face and hands brighten from dark night tones to red dial
details and white hands as the backlight is raised. The plaque shows the full
German weekday above the date. Leaving the bedside clock restores the previous
normal-screen brightness.
Swipe right from any area to return to the home menu. The clock synchronizes the ESP-IDF system time
with `pool.ntp.org` and uses the `Europe/Berlin` timezone for local time,
including daylight-saving changes. Wi-Fi credentials must be configured in
the ignored `main/secret.h` file.

CAM repeatedly fetches JPEG snapshots from the configured Q24 or T24. Tap the
image to switch between cameras; swipe right to return home. Set each camera's
host or full image URL and its individual credentials in `main/secret.h`.
A host alone uses the `ESP32Touch` image profile. HTTP Basic authentication
over HTTP is unencrypted; use HTTPS where supported. Weather artwork downloads
are paused while CAM is open.

The project uses
the Waveshare board-support component and LVGL; their pinned dependencies are
declared in `main/idf_component.yml`. The board's 16 MB flash and octal PSRAM
settings are in `sdkconfig.defaults`.

For local configuration, copy `main/secret_dummy.h` to `main/secret.h`
and replace the Wi-Fi dummy values. Set `WEATHER_ARTWORK_URL` to the public
HTTPS Nextcloud folder share link. `main/secret.h` is ignored by Git.
Set `FHEM_SLEEP_URL`, `FHEM_OFFICE_URL`, and `FHEM_LIVING_URL` to the FHEM
HTTP(S) URLs for the three rooms. Each endpoint must return a `jsonlist2` JSON
response containing exactly one device and one temperature reading with a
numeric `Value`. Include any required FHEM CSRF token in the URL. HTTP does not
encrypt the URL or the response. Redirects are not followed. An empty URL
disables the corresponding room and displays `--`.

## Project Structure

```
.
├── CMakeLists.txt       - Root build config
├── main/
│   ├── CMakeLists.txt   - Component config
│   ├── Application.cpp/.hpp - App startup and FreeRTOS loop
│   ├── NinaWarningData.cpp/.hpp - NINA warning parsing and town filtering
│   ├── NinaWarningService.cpp/.hpp - Background NINA polling
│   ├── ClockDesign/     - Shared clock interface and design-specific folders
│   │   ├── Aviator/     - Aviator clock and artwork
│   │   ├── Bedside/     - Bedside clock and artwork
│   │   ├── Locomotive/  - Locomotive clock and artwork
│   │   └── References/  - Other clock design references
│   ├── Display.cpp/.hpp - Waveshare BSP and LVGL locking
│   ├── MessageScreen.cpp/.hpp - Reusable text screen
│   ├── ScreenManager.cpp/.hpp - Home menu and screen navigation
│   ├── TimeService.cpp/.hpp - SNTP synchronization and Berlin time
│   ├── WeatherDesign/   - Weather data, dashboard layouts and artwork
│   ├── WifiManager.cpp/.hpp - Wi-Fi station connection
│   ├── idf_component.yml - Board display dependencies
│   ├── secret_dummy.h - Tracked credential template
│   ├── secret.h - Local credentials (Git-ignored)
│   └── main.cpp         - ESP-IDF entry point
├── docs/                - User and development documentation
├── tests/               - Host-side tests
├── sdkconfig            - ESP-IDF configuration
└── sdkconfig.defaults   - Board defaults for clean configurations
```

## Next Steps

- Visually verify both camera views and switching on the device, as well as
  weather artwork downloads and switching between weather designs.
- Configure separate indoor temperature sources when available.
- Investigate and implement doorbell detection, SIP calling, two-way audio,
  and door opening for the T24. These are not yet implemented.
- Determine requirements for automatic night mode and wake-up behavior;
  the current bedside clock provides manual brightness adjustment only.
