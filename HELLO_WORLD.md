# ESP32 Touch LCD Hello World (ESP-IDF + C++ + FreeRTOS)

**Status:** Working Hello World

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

## Project Structure

```
.
├── CMakeLists.txt       - Root build config
├── main/
│   ├── CMakeLists.txt   - Component config
│   └── main.cpp         - Entry point (C++ with FreeRTOS)
└── sdkconfig            - ESP-IDF configuration (auto-generated)
```

## Next Steps

This is your foundation. After verifying this works:
1. Add LCD display driver
2. Integrate LVGL for UI
3. Add WLAN connectivity
4. Progress to MOBOTIX features
