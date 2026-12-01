# Build und Flash-Anleitung für ESP32_Touch

## Schnellstart (PowerShell)

```powershell
# 1. Repository öffnen
cd C:\Users\Plettscher\Data\git\ESP32_Touch

# 2. Environment vorbereiten
$t = 'C:\Users\Plettscher\.espressif'
$env:IDF_PATH = 'C:\esp\v6.0\esp-idf'
$env:IDF_TOOLS_PATH = $t
$env:IDF_PYTHON_ENV_PATH = "$t\python_env\idf6.0_py3.14_env"
$env:PATH = "$t\python_env\idf6.0_py3.14_env\Scripts;$t\tools\ninja\1.12.1;$t\tools\ccache\4.12.1\ccache-4.12.1-windows-x86_64;$t\tools\xtensa-esp-elf\esp-15.2.0_20251204\xtensa-esp-elf\bin;" + $env:PATH

# 3. Bauen
& "$t\tools\cmake\4.0.3\bin\cmake.exe" --build build --parallel 6

# 4. COM-Port überprüfen (sollte COM10 sein)
[System.IO.Ports.SerialPort]::GetPortNames()

# 5. Flashen
$pythonExe = "$t\python_env\idf6.0_py3.14_env\Scripts\python.exe"
& $pythonExe -m esptool --chip esp32s3 --port COM10 --baud 460800 write-flash `
  --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x10000 build\ESP32_Touch_HelloWorld.bin
```

## Detaillierte Schritte

### 1. Environment-Setup

Das ESP-IDF und alle Tools befinden sich in:
- **IDF**: `C:\esp\v6.0\esp-idf`
- **Tools/Python**: `C:\Users\Plettscher\.espressif`

Folgende Umgebungsvariablen MÜSSEN gesetzt sein:
```
IDF_PATH = C:\esp\v6.0\esp-idf
IDF_TOOLS_PATH = C:\Users\Plettscher\.espressif
IDF_PYTHON_ENV_PATH = C:\Users\Plettscher\.espressif\python_env\idf6.0_py3.14_env
```

Die PATH muss erweitert werden um:
1. Python Virtual Env: `%IDF_TOOLS_PATH%\python_env\idf6.0_py3.14_env\Scripts`
2. Ninja: `%IDF_TOOLS_PATH%\tools\ninja\1.12.1`
3. ccache: `%IDF_TOOLS_PATH%\tools\ccache\4.12.1\ccache-4.12.1-windows-x86_64`
4. Xtensa Compiler: `%IDF_TOOLS_PATH%\tools\xtensa-esp-elf\esp-15.2.0_20251204\xtensa-esp-elf\bin`

### 2. Bauen

```powershell
# CMake build (nicht idf.py!)
& "C:\Users\Plettscher\.espressif\tools\cmake\4.0.3\bin\cmake.exe" --build build --parallel 6
```

Erfolgreich gebaut, wenn:
- Kein `error:` oder `FAILED` in der Ausgabe
- Exit code ist `0` (`$LASTEXITCODE -eq 0`)
- Die Datei `build\ESP32_Touch_HelloWorld.bin` existiert (~4,3 MB)

### 3. Device-Port überprüfen

**WICHTIG: Vor dem Flashen COM-Port prüfen!**

```powershell
[System.IO.Ports.SerialPort]::GetPortNames()
```

Ergebnis sollte `COM10` sein (oder welcher Port das Device hat).

### 4. Flashen

```powershell
$pythonExe = "C:\Users\Plettscher\.espressif\python_env\idf6.0_py3.14_env\Scripts\python.exe"
& $pythonExe -m esptool --chip esp32s3 --port COM10 --baud 460800 write-flash `
  --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x10000 build\ESP32_Touch_HelloWorld.bin
```

Erfolgreich geflasht, wenn:
- "Wrote x bytes" Meldung
- Kein Error

### 5. Serielle Ausgabe prüfen

Nach dem Flash kann man die Log-Ausgabe mit `picocom` oder ähnlich ansehen:

```powershell
# Beispiel mit PowerShell (einfache Variante)
$port = [System.IO.Ports.SerialPort]::new("COM10", 115200)
$port.Open()
while ($port.IsOpen) {
    try { Write-Host $port.ReadExisting() -NoNewline }
    catch { }
    Start-Sleep -Milliseconds 100
}
```

## Troubleshooting

### "Ambiguous version: X"
Stelle sicher, dass die richtige `IDF_PATH` gesetzt ist:
```powershell
$env:IDF_PATH
# → sollte sein: C:\esp\v6.0\esp-idf
```

### "ninja: command not found"
Ninja muss in der PATH sein:
```powershell
$env:PATH -split ';' | Where-Object { $_ -like '*ninja*' }
```

### "Failed to find CMakeLists.txt"
Build-Verzeichnis `build/` muss existieren. Kann neu angelegt werden:
```powershell
mkdir build
cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$env:IDF_PATH/tools/cmake/toolchain-esp32s3.cmake" ..
cd ..
```

### "write-flash: Permission denied" / "Failed opening device"
- Device-Treiber prüfen (sollte COM10 sein, nicht COM1 oder ähnlich)
- Device nicht doppelt offen (Serial Monitor schließen)
- Baud-Rate korrekt: `460800`

## Dateistruktur

```
C:\Users\Plettscher\Data\git\ESP32_Touch\
├── build/                          # Build-Output (CMake erzeugt)
│   └── ESP32_Touch_HelloWorld.bin   # Firmware für Flash
├── main/                           # Quellcode
│   ├── HomeScreen.cpp/hpp          # Home-Menü (4 Tiles)
│   ├── CameraScreen.cpp/hpp        # Live-Kamera
│   ├── CameraStream.cpp/hpp        # Kamera-Stream (Q24/T24)
│   ├── ScreenManager.cpp/hpp       # Screen-Navigation
│   ├── WeatherDesign/
│   │   ├── WeatherScreen.cpp/hpp   # Wetter-Screen
│   │   ├── WeatherArtwork.cpp/hpp  # Download & Caching (beide Designs)
│   │   ├── Artwork/
│   │   │   ├── Raw/                # 39× .bin Dateien (480×480 RGB565)
│   │   │   └── convert_to_rgb565.py # PNG→.bin Konvertierung
│   │   └── ...
│   ├── ClockDesign/                # Uhren-Designs
│   │   ├── ClockHand.hpp           # Zeiger-Sprite-Rendering
│   │   └── Bedside/                # Nachttisch-Uhr
│   ├── CMakeLists.txt              # Build-Konfiguration
│   ├── secret.h                    # Secrets (lokal, nicht committed)
│   ├── secret_dummy.h              # Vorlage für secrets
│   └── ...
├── backups/
│   ├── home-clock-before/          # Rollback-Stand der Home-Uhr
│   ├── home_glass_shoulder_cam_reference.png  # Referenzbild
│   └── ...
└── ...
```

## Wichtige Konfigurationsdateien

### `secret.h` (nicht committed)
Muss lokal vorhanden sein mit:
- WIFI SSID & Passwort
- NTP-Server
- Kamera-URLs (Q24, T24): `http://user:password@host/cgi-bin/image.jpg?imgprof=ESP32Touch`
- FHEM-Server und andere Konfiguration
- Nextcloud-URL für Wetter-Artwork: `WEATHER_ARTWORK_URL`

Vorlage: `secret_dummy.h` (kopieren & anpassen)

### `sdkconfig` / `sdkconfig.defaults`
ESP-IDF Konfiguration (u.a. Speicher, Display-Einstellungen)

## CI/CD oder Automatisierung

Für repetitives Bauen/Flashen kann man ein PowerShell-Skript schreiben:

```powershell
# build_and_flash.ps1
param([string]$Port = "COM10")

$t = 'C:\Users\Plettscher\.espressif'
$env:IDF_PATH = 'C:\esp\v6.0\esp-idf'
$env:IDF_TOOLS_PATH = $t
$env:IDF_PYTHON_ENV_PATH = "$t\python_env\idf6.0_py3.14_env"
$env:PATH = "$t\python_env\idf6.0_py3.14_env\Scripts;$t\tools\ninja\1.12.1;$t\tools\ccache\4.12.1\ccache-4.12.1-windows-x86_64;$t\tools\xtensa-esp-elf\esp-15.2.0_20251204\xtensa-esp-elf\bin;" + $env:PATH

Write-Host "Building..."
& "$t\tools\cmake\4.0.3\bin\cmake.exe" --build build --parallel 6
if ($LASTEXITCODE -ne 0) { Write-Error "Build failed"; exit 1 }

Write-Host "Flashing to $Port..."
$pythonExe = "$t\python_env\idf6.0_py3.14_env\Scripts\python.exe"
& $pythonExe -m esptool --chip esp32s3 --port $Port --baud 460800 write-flash `
  --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x10000 build\ESP32_Touch_HelloWorld.bin

Write-Host "Done!"
```

Nutzung:
```powershell
.\build_and_flash.ps1          # COM10 (default)
.\build_and_flash.ps1 -Port COM11  # Custom port
```
