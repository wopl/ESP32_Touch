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
I (XXX) HELLO_WORLD: Tick - FreeRTOS scheduler active
```

The display shows **Hello, World!** on a dark background. The project uses
the Waveshare board-support component and LVGL; their pinned dependencies are
declared in `main/idf_component.yml`. The board's 16 MB flash and octal PSRAM
settings are in `sdkconfig.defaults`.
Swipe left to show **Hello, Wolfram!**; swipe right to return to **Hello, World!**.

## Project Structure

```
.
├── CMakeLists.txt       - Root build config
├── main/
│   ├── CMakeLists.txt   - Component config
│   ├── Application.cpp/.hpp - App startup and FreeRTOS loop
│   ├── Display.cpp/.hpp - Waveshare BSP and LVGL locking
│   ├── MessageScreen.cpp/.hpp - Reusable text screen
│   ├── ScreenManager.cpp/.hpp - Two-screen swipe navigation
│   ├── idf_component.yml - Board display dependencies
│   └── main.cpp         - ESP-IDF entry point
├── sdkconfig            - ESP-IDF configuration
└── sdkconfig.defaults   - Board defaults for clean configurations
```

## Next Steps

This is your foundation. After verifying the display and touch:
1. Add WLAN connectivity
2. Add the clock, date, and weather interface
3. Progress to MOBOTIX features
