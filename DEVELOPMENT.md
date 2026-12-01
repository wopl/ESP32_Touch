# ESP32_Touch Development: Build & Flash Guide

**STATUS: Last built and flashed successfully on 2026-12-01**

---

## ⚠️ CRITICAL: How to Build & Flash This Project

This document explains the **exact process** that works. If you ignore this, you will hit the same errors we had before.

### The Problem We Solved

- `idf.py` command not found in PowerShell
- `IDF_PATH` environment variable not set
- Random PATH changes don't survive between commands
- Manual scripts break when environment resets

### The Solution: Use VS Code Extension (ONLY METHOD)

**Don't try to use `idf.py` directly on Windows.** Use the ESP-IDF extension's built-in commands. That's it.

---

## Prerequisites (Verify These First)

### 1. VS Code with ESP-IDF Extension

```
✓ Open VS Code
✓ Ctrl+Shift+X → Search "ESP-IDF" by Espressif
✓ Install version 2.3.0 or newer
✓ Check VS Code status bar → Should show "Device: ESP32-S3"
```

If you don't see "Device: ESP32-S3":
- Reload VS Code (`Ctrl+Shift+P` → "Developer: Reload Window")
- Wait 30 seconds for extension initialization

### 2. Project Configuration File

**File:** `.vscode/settings.json` (must exist in project root)

**Check contents:**
```json
{
  "idf.currentSetup": "C:\\esp\\v6.0\\esp-idf",
  "idf.portWin": "COM10",
  "idf.customExtraPaths": "C:\\Users\\Plettscher\\.espressif\\python_env\\idf6.0_py3.14_env\\Scripts"
}
```

**What this means:**
- `idf.currentSetup`: Where ESP-IDF is installed (the extension knows this)
- `idf.portWin`: Which COM port to use (COM10 on this machine)
- `customExtraPaths`: Python environment for tools

**Don't modify these unless you know what you're doing.**

### 3. USB Connection

- ESP32-S3 device connected via USB cable
- Device Manager shows "Ports (COM & LPT)" with your device
- Port matches `idf.portWin` in settings.json

Check device:
```powershell
Get-WmiObject Win32_SerialPort | Select-Object Name, Description
```

---

## How to Build

### Method 1: Command Palette (Recommended)

```
1. Ctrl+Shift+P  (opens Command Palette)
2. Type: ESP-IDF: Build
3. Press Enter
```

**What happens:**
- Extension sets environment variables automatically
- Runs build process
- Output appears in "ESP-IDF" terminal panel
- Build artifacts saved to `build/` folder

**Typical build output:**
```
-- Found Git: C:/Program Files/Git/cmd/git.exe
-- C compiler identification is GNU 15.2.0
-- CXX compiler identification is GNU 15.2.0
...
[100%] Built target ESP32_Touch_HelloWorld.elf
Total image size: 3,878,783 bytes
```

### Method 2: Keyboard Shortcut (If Configured)

Check `.vscode/tasks.json` for keyboard shortcuts, or configure one in VS Code settings.

### Method 3: ESP-IDF Explorer Panel (Alternative UI)

- Left sidebar → Click "E" icon (ESP-IDF)
- Click blue "Build" button
- Wait for completion

---

## How to Flash

### Method 1: Command Palette (Recommended)

```
1. Ctrl+Shift+P  (opens Command Palette)
2. Type: ESP-IDF: Flash
3. Press Enter
```

**What happens:**
- Detects device on COM10 automatically
- Flashes firmware in sections:
  - Bootloader at 0x00000000
  - Partition table at 0x00008000
  - Application at 0x00010000
- Verifies each section with hash
- Device resets ("Hard resetting via RTS pin...")

**Typical flash output:**
```
Connected to ESP32-S3 on COM10
Writing 'bootloader/bootloader.bin' at 0x00000000...
Writing 'partition_table/partition-table.bin' at 0x00008000...
Writing 'ESP32_Touch_HelloWorld.bin' at 0x00010000...
...
Wrote 3878896 bytes (1547369 compressed) in 24.0 seconds (1291.0 kbit/s)
Hash of data verified.
Hard resetting via RTS pin...
```

### Method 2: ESP-IDF Explorer Panel

- Left sidebar → Click "E" icon (ESP-IDF)
- Click blue "Flash" button
- Select port if prompted (usually COM10)

### Method 3: Both Build + Flash Together

```
1. Ctrl+Shift+P
2. Type: ESP-IDF: Build Flash Monitor
3. Press Enter
```

Builds, flashes, and opens serial monitor in one go.

---

## How to Monitor Serial Output

### Method 1: Command Palette

```
1. Ctrl+Shift+P
2. Type: ESP-IDF: Monitor
3. Press Enter
4. Press Ctrl+C to exit
```

**Output looks like:**
```
ets Jul 29 2019 12:21:46 rst:0x1 (POWERON_RESET)
...
Hello World!
```

### Method 2: ESP-IDF Explorer Panel

- Left sidebar → Click "E" icon (ESP-IDF)
- Click "Serial Monitor" button

---

## The Actual Build Process (What Happens Behind Scenes)

This is **exactly** what the extension does when you click Build:

```
Step 1: Setup Environment
├── Set IDF_PATH = C:\esp\v6.0\esp-idf
├── Set PATH += idf-exe location + tools + compiler
└── Set Python environment

Step 2: Configure Project
├── Run CMake with C:\esp\v6.0\esp-idf\tools\cmake\cmake.py
├── Load CMakeLists.txt from project root
├── Detect toolchain: xtensa-esp-elf-gcc (v15.2.0)
└── Generate build rules

Step 3: Compile
├── Compile C/C++ files in src/ and main/
├── Link object files
├── Generate ELF file
├── Extract binary sections
└── Create final image: ESP32_Touch_HelloWorld.bin

Step 4: Output
├── Firmware: build/ESP32_Touch_HelloWorld.bin (3,878,783 bytes)
├── Symbols: build/ESP32_Touch_HelloWorld.elf
├── Memory report: RAM/Flash usage
└── Status: ✓ BUILD SUCCESSFUL
```

The flash process then:

```
Step 1: Detect Device
├── Open serial port COM10
├── Identify chip: ESP32-S3 QFN56
└── Handshake with device

Step 2: Erase Flash
├── Erase 0x00000000-0x00005FFF (bootloader)
├── Erase 0x00008000-0x00008FFF (partition table)
└── Erase 0x00010000-0x003C2FFF (application)

Step 3: Write Sections
├── Write bootloader (22,496 bytes)
├── Write partition table (3,072 bytes)
└── Write application (3,878,896 bytes)

Step 4: Verify & Reset
├── Verify hash of each section
└── Hard reset device (RTS pin pulse)
```

---

## Troubleshooting

### Build Error: "Command 'ESP-IDF: Build' not found"

**Root Cause:** Extension not loaded

**Fix:**
1. Check sidebar: Do you see the "E" ESP-IDF icon?
   - If NO: Reload VS Code (`Ctrl+Shift+P` → "Developer: Reload Window")
2. Wait 30 seconds for extension to initialize
3. Check status bar: Should show "Device: ESP32-S3"
4. Try again

### Build Error: "IDF_PATH not set"

**Root Cause:** `.vscode/settings.json` is missing or corrupt

**Fix:**
1. Check file exists: `.vscode/settings.json`
2. Contains: `"idf.currentSetup": "C:\\esp\\v6.0\\esp-idf"`
3. If missing or wrong:
   - Open Command Palette
   - Run: `ESP-IDF: Configure ESP-IDF Extension`
   - Follow wizard
   - Restart VS Code

### Flash Error: "Device not found" or "Connection timeout"

**Root Cause:** Wrong port or device not detected

**Check:**
1. Is device connected? (Try different USB cable)
2. Device Manager shows port?
   ```powershell
   Get-WmiObject Win32_SerialPort | Select-Object Name, Description
   ```
3. Port matches settings.json? (`idf.portWin`)
4. No other program using the port? (Close serial monitor, etc.)

**Fix:**
1. Disconnect and reconnect USB
2. Run: `ESP-IDF: Select Port` (Ctrl+Shift+P)
3. Try flash again

### Flash Error: "Verification failed"

**Root Cause:** Corrupted data during transmission

**Fix:**
1. Use better USB cable
2. Try different USB port on computer
3. Hold BOOT button on device while flashing starts
4. Run: `ESP-IDF: Erase Flash` first, then try again

### Device Boots But Runs Old Firmware

**Root Cause:** Flash didn't complete or verify properly

**Fix:**
1. Full clean rebuild:
   - Command Palette: `ESP-IDF: Clean`
   - Command Palette: `ESP-IDF: Build`
   - Command Palette: `ESP-IDF: Flash`

---

## Clean Rebuild (Nuclear Option)

If you have strange errors, do a complete clean rebuild:

```
1. Ctrl+Shift+P → ESP-IDF: Clean
   (Deletes: build/, sdkconfig, all temp files)

2. Ctrl+Shift+P → ESP-IDF: Build
   (Full rebuild from scratch)

3. Ctrl+Shift+P → ESP-IDF: Flash
   (Fresh flash)
```

---

## Project Files Explained

| File | Purpose | Edit? |
|------|---------|-------|
| `.vscode/settings.json` | Extension configuration, paths, port | Only if path changes |
| `.vscode/c_cpp_properties.json` | C/C++ IntelliSense config | Let extension manage |
| `CMakeLists.txt` | Build recipe | Yes, when changing structure |
| `main/CMakeLists.txt` | Main component config | Yes, when adding files |
| `sdkconfig` | ESP-IDF build config | Auto-generated |
| `build/` | Compiled artifacts | Delete for clean build |

---

## Common VS Code Commands

| Shortcut | Command | What it does |
|----------|---------|-------------|
| `Ctrl+Shift+P` | Command Palette | Access any VS Code command |
| `Ctrl+Shift+P` → "ESP-IDF: Build" | Build | Compile firmware |
| `Ctrl+Shift+P` → "ESP-IDF: Flash" | Flash | Write to device |
| `Ctrl+Shift+P` → "ESP-IDF: Monitor" | Monitor | View serial output |
| `Ctrl+Shift+P` → "ESP-IDF: Build Flash Monitor" | All-in-one | Compile, flash, monitor |
| `Ctrl+Shift+P` → "ESP-IDF: Clean" | Clean | Delete build artifacts |
| `Ctrl+Shift+P` → "ESP-IDF: Menuconfig" | Config menu | Adjust ESP-IDF settings |
| `Ctrl+Shift+P` → "ESP-IDF: Select Port" | Select port | Change COM port |

---

## DO NOT DO THIS

❌ **Don't use `idf.py` directly in PowerShell**
   - It won't find the right paths
   - Environment resets between commands
   - Use the extension instead

❌ **Don't set `IDF_PATH` manually in Windows**
   - It gets reset when you restart
   - The extension handles this
   - Only set it for one PowerShell session if debugging

❌ **Don't copy or move build files around**
   - `build/` is auto-generated
   - Delete it for clean rebuild, don't copy it

❌ **Don't delete `.vscode/settings.json`**
   - Extension won't work
   - Device and port detection fails

❌ **Don't modify the binary files or partition addresses**
   - They're calculated correctly
   - Modifying them breaks flashing

---

## If Everything Fails

Nuclear reset procedure:

```powershell
# 1. Close VS Code completely

# 2. Delete build artifacts
Remove-Item -Recurse -Force "C:\Users\Plettscher\Data\git\ESP32_Touch\build"
Remove-Item -Force "C:\Users\Plettscher\Data\git\ESP32_Touch\sdkconfig"

# 3. Reopen VS Code
# 4. Ctrl+Shift+P → Developer: Reload Window
# 5. Wait 60 seconds for extension to reinitialize
# 6. Try building again
```

If that doesn't work, reconfigure the extension:

```
Ctrl+Shift+P → ESP-IDF: Configure ESP-IDF Extension
Follow the wizard, selecting:
  - ESP-IDF Path: C:\esp\v6.0\esp-idf
  - Python: (auto-detected)
  - Tools: (auto-detected)
Then reload VS Code and try again
```

---

## Success Indicators

✓ Build succeeds → You see: `Total image size: 3,878,783 bytes`  
✓ Flash succeeds → You see: `Hard resetting via RTS pin...`  
✓ Monitor works → You see boot messages and app logs  
✓ Device runs → Firmware executes after reset  

---

## References

- **ESP-IDF Docs:** https://docs.espressif.com/projects/esp-idf/
- **VS Code Extension:** https://github.com/espressif/vscode-esp-idf-extension
- **ESP32-S3 Datasheet:** Waveshare ESP32-S3-Touch-LCD-4B
- **This project:** `C:\Users\Plettscher\Data\git\ESP32_Touch`

---

**Updated:** 2026-12-01  
**Device:** ESP32-S3 (QFN56) on COM10  
**Firmware:** 3,878,783 bytes  
**Build Time:** ~2 minutes (first build)  
**Flash Time:** ~24 seconds
