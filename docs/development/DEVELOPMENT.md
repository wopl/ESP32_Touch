# ESP32_Touch Development: Build & Flash Guide

See the [build guide](./BUILD_AND_FLASH_GUIDE.md) for the tested Windows
command-line procedure and the [quick reference](./QUICK_START.md).

---

## Build and flash options

### The Problem We Solved

- `idf.py` command not found in PowerShell
- `IDF_PATH` environment variable not set
- Random PATH changes don't survive between commands
- Manual scripts break when environment resets

### Using ESP-IDF

The VS Code extension is one option. Alternatively, initialize an ESP-IDF
terminal and run `idf.py`, or use the tested incremental CMake and esptool
commands in the build guide.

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

**File:** `.vscode/settings.json` (optional local VS Code configuration)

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
- `idf.portWin`: Which COM port to use (COM10 was used previously)
- `customExtraPaths`: Python environment for tools

**Don't modify these unless you know what you're doing.**

### 3. USB Connection

- ESP32-S3 device connected via USB cable
- Device Manager shows "Ports (COM & LPT)" with your device
- When using the extension, select the port connected to the device.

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
Successfully created ESP32-S3 image.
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
- Uses the selected device port (COM10 was used previously)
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
Wrote application data at 0x00010000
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

The ESP-IDF build generally follows these steps; tool paths depend on the
configured environment:

```
Step 1: Setup Environment
├── Set IDF_PATH = C:\esp\v6.0\esp-idf
├── Set PATH += idf-exe location + tools + compiler
└── Set Python environment

Step 2: Configure Project
├── Configure the project with ESP-IDF and CMake
├── Load CMakeLists.txt from project root
├── Detect toolchain: xtensa-esp-elf-gcc (v15.2.0)
└── Generate build rules

Step 3: Compile
├── Compile C/C++ files in main/
├── Link object files
├── Generate ELF file
├── Extract binary sections
└── Create final image: ESP32_Touch_HelloWorld.bin

Step 4: Output
├── Firmware: build/ESP32_Touch_HelloWorld.bin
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
├── Erase the required bootloader and partition-table regions
└── Erase the required application region

Step 3: Write Sections
├── Write bootloader
├── Write partition table
└── Write application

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

**Possible cause:** The ESP-IDF extension or environment is not configured.

**Fix:** Initialize the ESP-IDF terminal environment, or run
`ESP-IDF: Configure ESP-IDF Extension` if using the extension.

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
4. Check the selected port and flash output before retrying.

### Device Boots But Runs Old Firmware

**Root Cause:** Flash didn't complete or verify properly

**Fix:**
1. Full clean rebuild:
   - Command Palette: `ESP-IDF: Clean`
   - Command Palette: `ESP-IDF: Build`
   - Command Palette: `ESP-IDF: Flash`

---

## Clean rebuild

If you have strange errors, do a complete clean rebuild:

```
1. Ctrl+Shift+P → ESP-IDF: Clean
   (Cleans generated build files)

2. Ctrl+Shift+P → ESP-IDF: Build
   (Full rebuild from scratch)

3. Ctrl+Shift+P → ESP-IDF: Flash
   (Fresh flash)
```

---

## Project Files Explained

| File | Purpose | Edit? |
|------|---------|-------|
| `.vscode/settings.json` | Optional local extension configuration, paths, port | Only if needed |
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

Initialize the ESP-IDF environment before using `idf.py` in PowerShell.
Environment changes are local to the current process, so set them again in
a new terminal when needed.

❌ **Don't copy or move build files around**
   - `build/` is auto-generated
   - Delete it for clean rebuild, don't copy it

Keep any local `.vscode/settings.json` settings you need; the folder is
Git-ignored and does not have to exist when building from a configured terminal.

❌ **Don't modify the binary files or partition addresses**
   - They're calculated correctly
   - Modifying them breaks flashing

---

## If Everything Fails

First check the tool environment, selected device port, and build or flash
errors. Preserve `sdkconfig` and recovery data. If using the extension,
reconfigure it if needed:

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

- Build succeeds: the firmware image is generated with no build errors.
- Flash succeeds: the written data is verified and the device resets.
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
**Firmware:** `build/ESP32_Touch_HelloWorld.bin`
