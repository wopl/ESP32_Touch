# ESP32 Touch LCD Hello World (ESP-IDF + C++ + FreeRTOS)

**Status:** Weather dashboard and clocks on the display

## Quick Build & Flash

### Prerequisites
Ensure you have:
- ESP-IDF installed and `IDF_PATH` environment variable set
- ESP32-S3-Touch-LCD-4B connected via USB

### Build
```bash
idf.py build
```

### Flash
```bash
idf.py flash
```

### Monitor
```bash
idf.py monitor
```

You should see serial output:
```
I (XXX) HELLO_WORLD: Hello World from ESP32-S3!
I (XXX) HELLO_WORLD: Running on FreeRTOS with C++
```

The first page shows a weather dashboard. Tap it to switch between the two
designs. The outdoor measurements come from the DWD Köln/Bonn station near
Lohmar, not from a station in Lohmar itself. Observations are normally hourly;
the device checks for updates every five minutes and retries failures after
15 seconds. The displayed DWD time is the observation time. Observations over
three hours old, or unavailable measurements, are shown as `--`. A positive
precipitation amount is labelled `1h` and is the amount from the preceding
hour, not necessarily rain happening now.

The sky artwork is illustrative rather than a live photograph. When fresh
cloud cover is at least 85%, the dashboard requests an overcast scene; for
other available cloud values it requests the original artwork. Scenes are
downloaded from the configured public Nextcloud share. If cloud data is
missing or stale, or the requested scene is not yet available, it shows a
locally stored plain blue sky without weather imagery while retaining the
dashboard artwork and the landscape in design #3. Failed downloads are
retried after 15 seconds.
The scenes do not yet depict day/night or precipitation type.
The outdoor measurement accents are blue below 13°C, green from 13°C through
24°C, and orange above 24°C. Indoor temperatures are clearly marked example
values until a data source is provided; the intended update delay after
integration is at most approximately two minutes.

The dashboard PNGs intended for the future Nextcloud collection are in
`main/WeatherDesign/Artwork/`. The `Embedded/` subfolder contains the encoded
versions used by the firmware, and `References/` holds the original concepts
and discarded overlay. Designs #1 and #3 each have day and night scenes for
clear, partly cloudy, overcast, fog, rain, showers, snow and thunderstorms.
The day/night and weather-category scenes are not yet selected by the firmware.
The current selection downloads `weather_background_1.png`,
`weather_background_1_overcast.png`, `weather_background_3.png` and
`weather_background_3_overcast.png` from the root of the share as needed.

Swipe left to show the locomotive-inspired clock, with a central dial, brass hands, seconds and
24-hour sub-dials, and a date/status plaque. Tap the clock to cycle between
the locomotive, aviator, and bedside designs; the aviator's red hand indicates UTC on
its 24-hour scale, with 6 omitted where the date window overlaps it. The aviator
background and rotating hand artwork are derived from the selected reference.
The original aviator background is retained alongside the warmer display version.
On the bedside clock, drag up or down to continuously adjust the backlight
between 1% and 100%. A 200-pixel drag covers the full range. The face and
hands brighten from dark night tones to red dial details and white hands as the
backlight is raised. The plaque shows the full German weekday above the date.
Its last setting is retained while the device is running; leaving the bedside
clock restores the previous brightness.
Swipe right to return to the weather screen, and swipe left to return to the
selected clock. The clock synchronizes the ESP-IDF system time
with `pool.ntp.org` and uses the `Europe/Berlin` timezone for local time,
including daylight-saving changes. Wi-Fi credentials must be configured in
the ignored `main/secret.h` file.

The project uses
the Waveshare board-support component and LVGL; their pinned dependencies are
declared in `main/idf_component.yml`. The board's 16 MB flash and octal PSRAM
settings are in `sdkconfig.defaults`.

For local configuration, copy `main/secret_dummy.h` to `main/secret.h`
and replace the Wi-Fi dummy values. Set `WEATHER_ARTWORK_URL` to the public
HTTPS Nextcloud folder share link. `main/secret.h` is ignored by Git.

## Project Structure

```
.
├── CMakeLists.txt       - Root build config
├── main/
│   ├── CMakeLists.txt   - Component config
│   ├── Application.cpp/.hpp - App startup and FreeRTOS loop
│   ├── ClockDesign/     - Shared clock interface and design-specific folders
│   │   ├── Aviator/     - Aviator clock and artwork
│   │   ├── Bedside/     - Bedside clock and artwork
│   │   ├── Locomotive/  - Locomotive clock and artwork
│   │   └── References/  - Other clock design references
│   ├── Display.cpp/.hpp - Waveshare BSP and LVGL locking
│   ├── MessageScreen.cpp/.hpp - Reusable text screen
│   ├── ScreenManager.cpp/.hpp - Two-screen swipe navigation
│   ├── TimeService.cpp/.hpp - SNTP synchronization and Berlin time
│   ├── WeatherDesign/   - Weather data, dashboard layouts and artwork
│   ├── WifiManager.cpp/.hpp - Wi-Fi station connection
│   ├── idf_component.yml - Board display dependencies
│   ├── secret_dummy.h - Tracked credential template
│   ├── secret.h - Local credentials (Git-ignored)
│   └── main.cpp         - ESP-IDF entry point
├── sdkconfig            - ESP-IDF configuration
└── sdkconfig.defaults   - Board defaults for clean configurations
```

## Next Steps

Next steps:
1. Connect the indoor temperature data source when available
2. Progress to MOBOTIX features
