# Build and Flash Instructions

See the [build guide](./BUILD_AND_FLASH_GUIDE.md) for the tested Windows
command-line procedure and the [quick reference](./QUICK_START.md) for
common commands.

This document explains how to build and flash the ESP32_Touch project to your ESP32-S3-Touch-LCD device.

## TL;DR (30 seconds)

```
1. Ctrl+Shift+P → Type: ESP-IDF: Build → Enter
2. Ctrl+Shift+P → Type: ESP-IDF: Flash → Enter
3. Device reboots with new firmware ✓
```

Alternatively, use `idf.py` in an initialized ESP-IDF environment or the
tested CMake/esptool commands in the build guide.

## Prerequisites

### 1. Visual Studio Code with ESP-IDF Extension
- Install [Visual Studio Code](https://code.visualstudio.com/)
- Install the [Espressif ESP-IDF Extension](https://github.com/espressif/vscode-esp-idf-extension)
  - Open VS Code Extensions (Ctrl+Shift+X)
  - Search for "ESP-IDF" by Espressif
  - Click "Install"
  - Wait for initialization (check status bar for "Device: ESP32-S3")

### 2. ESP-IDF Installation
The ESP-IDF Extension will guide you through installing ESP-IDF on first use. Follow these steps:

1. **Open VS Code** in the ESP32_Touch project folder
2. The ESP-IDF Extension will prompt you to set up ESP-IDF
3. Choose your preferred installation method:
   - **Automatic (Recommended):** Let the extension download and install everything
   - **Manual:** Install from [ESP-IDF GitHub](https://github.com/espressif/esp-idf)

### 3. Hardware
- ESP32-S3-Touch-LCD-4B connected via USB
- Verify the detected port; COM10 was used previously on this machine

## Building the Project

### Using VS Code

The ESP-IDF extension is one option; a properly initialized terminal also works.

1. **Open the project in VS Code:**
   ```bash
   code .
   ```

2. **Wait for ESP-IDF Extension to initialize** 
   - Check status bar → Should show "Device: ESP32-S3"
   - If not: Ctrl+Shift+P → "Developer: Reload Window" → Wait 30 seconds

3. **Build the project:**
   - **Quickest way:** Ctrl+Shift+P → type "ESP-IDF: Build" → press Enter
   - **Alternative:** Click ESP-IDF icon (left sidebar) → Click "Build" button
   - Wait for build to complete (1-2 minutes first time, faster after)

**Successful build output:**
```
-- C compiler identification is GNU 15.2.0
...
[100%] Built target ESP32_Touch_HelloWorld.elf
Successfully created ESP32-S3 image.
```

### Using a terminal

Initialize the ESP-IDF environment in the terminal before running `idf.py build`.
The build guide also documents the tested CMake command for an already
configured build directory.

## Flashing the Device

### Using VS Code

An initialized terminal can also be used; see the build guide.

1. **Connect the device via USB** (if not already connected)

2. **Flash using Command Palette (quickest):**
   - Ctrl+Shift+P → type "ESP-IDF: Flash" → press Enter
   - Select the actual device port if prompted
   - Flash process starts (~24 seconds)

3. **Alternative: ESP-IDF Explorer button:**
   - Click ESP-IDF icon (left sidebar)
   - Click "Flash" button
   - Wait for completion

**Successful flash output:**
```
Connected to ESP32-S3 on COM10
Writing 'bootloader/bootloader.bin' at 0x00000000...
Writing 'partition_table/partition-table.bin' at 0x00008000...
Writing 'ESP32_Touch_HelloWorld.bin' at 0x00010000...
...
Wrote application data at 0x00010000
Verifying written data...
Hash of data verified.
Hard resetting via RTS pin...
```

### Using a terminal

In an initialized ESP-IDF terminal, run `idf.py -p COM10 flash`, replacing
`COM10` with the actual port. This writes all configured flash images.
The build guide also documents an application-only flash.

### Finding Your Device Port

**Windows:**
- Open Device Manager (devmgmt.msc)
- Look under "Ports (COM & LPT)"
- Your device appears as "USB Serial Device (COMx)"
- **Last used on this machine:** COM10; verify the current port first.

**Check port in PowerShell:**
```powershell
Get-WmiObject Win32_SerialPort | Select-Object Name, Description
```

**Change port if needed:**
- Ctrl+Shift+P → "ESP-IDF: Select Port"
- Or edit `.vscode/settings.json` → change `"idf.portWin"`

## Monitoring Serial Output

After flashing, you can monitor the device's serial output:

### Method 1: VS Code (Recommended)

```
Ctrl+Shift+P → type "ESP-IDF: Monitor" → press Enter
Press Ctrl+C to exit
```

**Output looks like:**
```
ets Jul 29 2019 12:21:46 rst:0x1 (POWERON_RESET)
...
Hello World!
```

### Method 2: ESP-IDF Explorer Panel

- Click ESP-IDF icon (left sidebar)
- Click "Serial Monitor" button
- Press Ctrl+C to exit

## Combining Build + Flash + Monitor

```
Ctrl+Shift+P → type "ESP-IDF: Build Flash Monitor" → press Enter
```

This does everything in sequence:
1. Builds the firmware
2. Flashes to device
3. Opens serial monitor showing output

## Troubleshooting

### "ESP-IDF: Build" command not found

**Cause:** Extension not initialized

**Fix:**
1. Check left sidebar for ESP-IDF "E" icon
2. If missing: Ctrl+Shift+X → Search "ESP-IDF" → Install
3. Reload VS Code: Ctrl+Shift+P → "Developer: Reload Window"
4. Wait 30 seconds for extension to load
5. Check status bar: Should show "Device: ESP32-S3"

### Build fails with "IDF_PATH not set"

**Possible cause:** ESP-IDF extension or environment is not configured.

**Fix:** Initialize the ESP-IDF environment in the terminal or configure the
ESP-IDF extension using `ESP-IDF: Configure ESP-IDF Extension`.

### Flash fails: "Device not found" or "Connection timeout"

**Check:**
1. Device connected via USB?
2. Device Manager shows port? (Check with PowerShell command above)
3. Port is COM10? (Or correct port configured)

**Fix:**
1. Try different USB cable
2. Try different USB port on computer
3. Disconnect and reconnect USB
4. Ctrl+Shift+P → "ESP-IDF: Select Port"
5. Try flashing again

### Verification failed during flash

**Cause:** Corrupted data, bad USB cable, or interference

**Fix:**
1. Use better quality USB cable
2. Try different USB port
3. Hold BOOT button while flashing starts
4. Full clean rebuild:
   - Ctrl+Shift+P → "ESP-IDF: Clean"
   - Ctrl+Shift+P → "ESP-IDF: Build"
   - Ctrl+Shift+P → "ESP-IDF: Flash"

### Device boots but old firmware still running

**Cause:** Flash didn't complete properly

**Fix:**
1. Check the build and flash output, including the selected port and verification.
2. Rebuild and flash again if necessary. Preserve device data and recovery backups.

## Project Configuration

### Critical Files

| File | Purpose | Edit? |
|------|---------|-------|
| `.vscode/settings.json` | Optional local ESP-IDF paths and port | Only if needed |
| `.vscode/c_cpp_properties.json` | C/C++ IntelliSense | Let extension manage |
| `CMakeLists.txt` | Build recipe | Yes, when changing structure |
| `main/CMakeLists.txt` | Main component | Yes, when adding files |
| `sdkconfig` | ESP-IDF configuration | Auto-generated, don't edit |
| `build/` | Compiled artifacts | Delete for clean build |

### Changing the target chip

```
Ctrl+Shift+P → "ESP-IDF: Set Target to..."
Select: esp32s3
Then build again
```

### Configuration Menu

```
Ctrl+Shift+P → "ESP-IDF: Menuconfig"
Adjust settings, save
Then build and flash
```

## Notes

- **First build:** Takes 1-2 minutes (dependencies compile)
- **Subsequent builds:** Faster (incremental compilation)
- **Device resets automatically** after flashing
- **Serial monitor** shows boot messages after reset
- **Build artifacts** in `build/` folder are auto-generated, safe to delete

## References

- [ESP-IDF Official Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/)
- [VS Code ESP-IDF Extension GitHub](https://github.com/espressif/vscode-esp-idf-extension)
- [ESP32-S3-Touch-LCD-4B Hardware Guide](https://github.com/espressif/esp-dev-kits/tree/master/esp32-s3-touch-lcd-4b)
- [Device Datasheet](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-4B)

**For detailed build/flash information:** See `DEVELOPMENT.md`  
**For quick reference:** See `QUICK_START.md`
