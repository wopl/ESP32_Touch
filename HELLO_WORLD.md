# ESP32 Touch LCD Hello World (ESP-IDF + C++ + FreeRTOS)

**Status:** Working Hello World on the display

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

The display shows **Hello, World!** on a dark background. Swipe left to show
the locomotive-inspired clock, with a central dial, brass hands, seconds and
24-hour sub-dials, and a date/status plaque. Swipe right to return.
The clock synchronizes the
ESP-IDF system time with `pool.ntp.org` and uses the `Europe/Berlin` timezone,
including daylight-saving changes. Wi-Fi credentials must be configured in the
ignored `main/secret.h` file.

The project uses
the Waveshare board-support component and LVGL; their pinned dependencies are
declared in `main/idf_component.yml`. The board's 16 MB flash and octal PSRAM
settings are in `sdkconfig.defaults`.

For local Wi-Fi credentials, copy `main/secret_dummy.h` to `main/secret.h`
and replace the dummy values. `main/secret.h` is ignored by Git.

## Project Structure

```
.
├── CMakeLists.txt       - Root build config
├── main/
│   ├── CMakeLists.txt   - Component config
│   ├── Application.cpp/.hpp - App startup and FreeRTOS loop
│   ├── ClockDesign/     - Clock designs, backgrounds, and reference images
│   ├── Display.cpp/.hpp - Waveshare BSP and LVGL locking
│   ├── MessageScreen.cpp/.hpp - Reusable text screen
│   ├── ScreenManager.cpp/.hpp - Two-screen swipe navigation
│   ├── TimeService.cpp/.hpp - SNTP synchronization and Berlin time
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
1. Add weather data to the clock screen
2. Progress to MOBOTIX features
