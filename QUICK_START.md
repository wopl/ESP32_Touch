# QUICK BUILD & FLASH REFERENCE

## ⚡ 30-Second Version

```
1. Ctrl+Shift+P  →  Type: ESP-IDF: Build  →  Enter
2. Ctrl+Shift+P  →  Type: ESP-IDF: Flash  →  Enter
3. Done!
```

**That's it.** No other steps needed.

---

## Common Tasks

### Build the project
```
Ctrl+Shift+P → ESP-IDF: Build
```

### Flash to device
```
Ctrl+Shift+P → ESP-IDF: Flash
```

### View serial output
```
Ctrl+Shift+P → ESP-IDF: Monitor
Press Ctrl+C to exit
```

### Build + Flash + Monitor all at once
```
Ctrl+Shift+P → ESP-IDF: Build Flash Monitor
```

### Clean build (delete build artifacts)
```
Ctrl+Shift+P → ESP-IDF: Clean
Then build again
```

### Change COM port
```
Ctrl+Shift+P → ESP-IDF: Select Port
```

---

## If Build/Flash Fails

### Check 1: Is the extension installed?
- Look at left sidebar for "E" (ESP-IDF) icon
- If not there: Ctrl+Shift+X → Search "ESP-IDF" → Install

### Check 2: Is device connected?
```powershell
Get-WmiObject Win32_SerialPort | Select-Object Name, Description
```
Should show your device on COM10

### Check 3: Try reloading VS Code
```
Ctrl+Shift+P → Developer: Reload Window
Wait 30 seconds
Try again
```

### Check 4: Full reset (Nuclear)
1. Close VS Code completely
2. Delete: `C:\Users\Plettscher\Data\git\ESP32_Touch\build`
3. Delete: `C:\Users\Plettscher\Data\git\ESP32_Touch\sdkconfig`
4. Reopen VS Code
5. Ctrl+Shift+P → Developer: Reload Window
6. Wait 60 seconds
7. Try building again

---

## Success Indicators

✓ Build output ends with: `Total image size: 3,878,783 bytes`  
✓ Flash output ends with: `Hard resetting via RTS pin...`  
✓ Device restarts after flashing  
✓ Serial monitor shows boot messages  

---

## DO NOT

❌ Use `idf.py` directly in PowerShell  
❌ Set `IDF_PATH` manually  
❌ Delete `.vscode/settings.json`  
❌ Modify firmware binary files  

---

**For detailed info, see:** `DEVELOPMENT.md` in project root
