# Build und Flash-Anleitung für ESP32_Touch

## Voraussetzungen und Wiederherstellung

Stand: 1. Dezember 2026. Die nachfolgenden Pfade und Versionen beschreiben
die zuletzt erfolgreich verwendete Windows-Installation, keine Garantie für
andere Rechner. Vor einem Build prüfen, ob sie noch vorhanden sind:

| Voraussetzung | Zuletzt verwendeter Wert |
|---|---|
| Projektverzeichnis | `C:\Users\Plettscher\Data\git\ESP32_Touch` |
| Zielhardware | ESP32-S3-Touch-LCD-4B, 16 MB Flash, 8 MB Octal-PSRAM |
| ESP-IDF | 6.0.0, `C:\esp\v6.0\esp-idf` |
| ESP-IDF-Tools | `C:\Users\Plettscher\.espressif` |
| Python-Umgebung | `C:\Users\Plettscher\.espressif\python_env\idf6.0_py3.14_env` (Python 3.14.4) |
| CMake / Ninja | 4.0.3 / 1.12.1 |
| Compiler | Xtensa ESP-ELF `esp-15.2.0_20251204` |
| Compiler-Cache | ccache 4.12.1, im zuletzt verwendeten Build eingebunden |
| Python-Werkzeuge | esptool 5.4.0, idf-component-manager 3.1.2, pyserial 3.5 |
| Serieller Port | zuletzt COM10; vor jedem Flashen erneut prüfen |

Die genauen Python-Abhängigkeiten und Constraints gehören zur installierten
ESP-IDF-Version. Die ESP-IDF-Installation und ihre Python-Umgebung müssen
vollständig sein; die wenigen Versionen in der Tabelle sind keine vollständige
Paketliste. ESP-IDF-Installations- und Export-Skripte richten die Umgebung ein.
Für die ROM-Debugsymbole ist das Paket unter
`C:\Users\Plettscher\.espressif\tools\esp-rom-elfs\20241011` vorhanden;
eine vollständig exportierte ESP-IDF-Umgebung muss es für GDB verfügbar machen.

### Projektdateien und Abhängigkeiten

- `CMakeLists.txt` und `main/CMakeLists.txt` definieren das Projekt, die
  Quelldateien und die einzubettenden Binärdateien. Alle dort unter
  `EMBED_FILES` aufgeführten Dateien müssen vorhanden und echte Binärdateien
  sein, keine Git-LFS-Zeiger.
- `sdkconfig`, `sdkconfig.defaults` und `partitions.csv` enthalten die
  Board-, Speicher- und Partitionskonfiguration. Das Ziel ist `esp32s3`;
  `partitions.csv` definiert eine 12-MB-Factory-App-Partition. `sdkconfig`
  und Gerätesicherungen vor einer Neukonfiguration erhalten.
- `main/idf_component.yml` und `dependencies.lock` beschreiben die direkten
  und aufgelösten Komponenten. Zuletzt verwendet: cJSON 1.7.19~2,
  esp_jpeg 1.3.2, LVGL 9.5.0 und Waveshare-BSP 2.0.0. Die vollständige
  transitive Liste und Komponenten-Hashes stehen in `dependencies.lock`.
  Die Komponenten waren zuletzt in `managed_components/` vorhanden; bei
  einer Neuinstallation müssen sie anhand des Lockfiles verfügbar sein.
- Ein frischer Checkout braucht auch die Git-LFS-Objekte für die Binärdateien.
  Sind Komponenten oder LFS-Objekte nicht lokal verfügbar, wird Zugriff auf
  deren jeweilige Quelle benötigt. Die Projektkopie allein garantiert keinen
  Offline-Neuaufbau.
- `main/secret.h` muss lokal existieren; die Vorlage ist `main/secret_dummy.h`.
  Für funktionierende Netzwerkdienste müssen die eigenen Werte gesetzt sein.
  Weder `secret.h` noch Firmware-Images mit eingebetteten Zugangsdaten
  veröffentlichen oder weitergeben.
- `build/` und `managed_components/` sind lokale, Git-ignorierte Verzeichnisse.
  Der nachstehende CMake-Befehl benötigt einen bereits konfigurierten Build.
  Nach einem Projektumzug oder auf einem neuen Rechner ESP-IDF neu konfigurieren,
  statt einen Build-Cache mit alten absoluten Pfaden zu übernehmen.

### Vor Build und Flash prüfen

1. Im Repository-Stamm prüfen, dass die oben genannten Quelldateien,
   Konfigurationen, Assets, lokale `secret.h` und Werkzeugpfade vorhanden sind.
   Geheimniswerte dabei nicht ausgeben.
2. ESP-IDF-Umgebung im selben Terminal initialisieren. Der folgende Schnellstart
   zeigt die zuletzt funktionierende manuelle Umgebung für den inkrementellen
   Build. Bei fehlenden Werkzeugen oder Python-Paketen zuerst die passende
   ESP-IDF-Installation einschließlich ihrer Abhängigkeiten wiederherstellen.
3. Existiert kein passender Build-Cache, im vollständig initialisierten
   ESP-IDF-Terminal `idf.py build` ausführen. Für einen inkrementellen Build
   den CMake-Befehl unten verwenden. Ein erfolgreicher Exit-Code und die
   erzeugte Firmware sind erforderlich; nicht nach einem fehlgeschlagenen
   Build ein altes Image flashen.
4. USB-Verbindung und tatsächlichen COM-Port prüfen; andere serielle Monitore
   schließen. Für einen vollständigen Flash die von ESP-IDF erzeugten
   Flash-Argumente in `build/flash_args` prüfen. Zuletzt waren Bootloader
   `0x0`, Partitionstabelle `0x8000` und Anwendung `0x10000`; Modus DIO,
   80 MHz, 16 MB. Werte können sich bei Konfigurationsänderungen ändern.
5. Den Schnellstart nur für ein bereits passend eingerichtetes Gerät und
   unveränderten Bootloader/Partitionstabelle verwenden: Er schreibt nur die
   Anwendung. Andernfalls die benötigten Bereiche mit dem ESP-IDF-Flashprozess
   schreiben. Gerätesicherung erhalten; keinen vollständigen Flash-Erase als
   pauschalen Fehlerbehebungsschritt verwenden.
6. Erfolgreiches Flashen anhand des Exit-Codes und `Hash of data verified`
   bestätigen. Für die Funktionsprüfung anschließend die serielle Ausgabe und
   das Display prüfen.

## Schnellstart (PowerShell)

```powershell
# 1. Repository öffnen
cd C:\Users\Plettscher\Data\git\ESP32_Touch

# 2. Environment vorbereiten
$t = 'C:\Users\Plettscher\.espressif'
$env:IDF_PATH = 'C:\esp\v6.0\esp-idf'
$env:IDF_TOOLS_PATH = $t
$env:IDF_PYTHON_ENV_PATH = "$t\python_env\idf6.0_py3.14_env"
$env:ESP_IDF_VERSION = '6.0'
$env:PATH = "$t\python_env\idf6.0_py3.14_env\Scripts;$t\tools\ninja\1.12.1;$t\tools\cmake\4.0.3\bin;$t\tools\ccache\4.12.1\ccache-4.12.1-windows-x86_64;$t\tools\xtensa-esp-elf\esp-15.2.0_20251204\xtensa-esp-elf\bin;" + $env:PATH

# 3. Bauen
& "$t\tools\cmake\4.0.3\bin\cmake.exe" --build build --parallel 6
if ($LASTEXITCODE -ne 0) { throw "Build fehlgeschlagen; nicht flashen." }

# 4. COM-Port überprüfen (COM10 war zuletzt verwendet)
[System.IO.Ports.SerialPort]::GetPortNames()

# 5. Nur die Anwendung flashen (wenn Bootloader und Partitionstabelle passen)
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
5. CMake: `%IDF_TOOLS_PATH%\tools\cmake\4.0.3\bin`

### 2. Bauen

```powershell
# Inkrementeller CMake-Build eines bereits konfigurierten build-Verzeichnisses
& "C:\Users\Plettscher\.espressif\tools\cmake\4.0.3\bin\cmake.exe" --build build --parallel 6
```

Erfolgreich gebaut, wenn:
- Exit code ist `0` (`$LASTEXITCODE -eq 0`)
- Die Datei `build\ESP32_Touch_HelloWorld.bin` existiert (~4,3 MB)

Bei der letzten CMake-Neukonfiguration meldete die optionale GDB-Initialisierung
ein fehlendes `ESP_ROM_ELF_DIR`; der Firmware-Build lief trotzdem erfolgreich
durch. Für das ROM-Debugging muss die ESP-IDF-Umgebung vollständig
initialisiert werden.

### 3. Device-Port überprüfen

**WICHTIG: Vor dem Flashen COM-Port prüfen!**

```powershell
[System.IO.Ports.SerialPort]::GetPortNames()
```

`COM10` war zuletzt der Geräte-Port; der tatsächlich angezeigte Port ist zu verwenden.

### 4. Flashen

```powershell
$pythonExe = "C:\Users\Plettscher\.espressif\python_env\idf6.0_py3.14_env\Scripts\python.exe"
& $pythonExe -m esptool --chip esp32s3 --port COM10 --baud 460800 write-flash `
  --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x10000 build\ESP32_Touch_HelloWorld.bin
```

Dieser Befehl schreibt nur die Anwendung. Bei geänderter Partitionstabelle,
Bootloader oder einem neuen Gerät ist ein vollständiger ESP-IDF-Flash nötig.
Erfolgreich geflasht, wenn:
- "Wrote x bytes" Meldung
- `Hash of data verified` und kein Fehler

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

### Build-Verzeichnis nicht konfiguriert
Der CMake-Befehl oben setzt ein bereits von ESP-IDF konfiguriertes
`build/`-Verzeichnis voraus. Für die Erstkonfiguration im initialisierten
ESP-IDF-Terminal im Repository-Stamm `idf.py build` ausführen oder die
Build-Funktion der ESP-IDF-VS-Code-Erweiterung verwenden.

### "write-flash: Permission denied" / "Failed opening device"
- Den tatsächlich angezeigten Geräte-Port prüfen (zuletzt COM10)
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
Muss lokal vorhanden sein. Für die jeweiligen Netzwerkdienste konfigurieren:
- Wi-Fi-SSID und Passwort
- Kamera-Hosts oder vollständige Bild-URLs und separate Zugangsdaten für Q24
  und T24 (HTTP Basic)
- FHEM-URLs für Raumtemperaturen
- Nextcloud-URL für Wetter-Artwork: `WEATHER_ARTWORK_URL`

Vorlage: `main/secret_dummy.h` nach `main/secret.h` kopieren und anpassen.
Der NTP-Server `pool.ntp.org` ist derzeit im Code festgelegt.

### `sdkconfig` / `sdkconfig.defaults`
ESP-IDF Konfiguration (u.a. Speicher, Display-Einstellungen)

## Build-Hilfsskript

Das Skript verwendet die lokalen Tool-Pfade und setzt ein bereits konfiguriertes
`build/` voraus. Es baut und flasht standardmäßig nur die Anwendung.
Nutzung vom Repository-Stammverzeichnis:
```powershell
.\scripts\build_and_flash.ps1          # COM10 (default)
.\scripts\build_and_flash.ps1 -Port COM11  # Custom port
```

Auf diesem Rechner war die Skriptausführung durch die PowerShell-Policy
blockiert; das Skript wurde daher nicht ausgeführt. In diesem Fall die
Einzelbefehle oben verwenden oder die Policy mit dem Administrator klären.
