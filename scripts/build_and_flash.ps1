#!/usr/bin/env pwsh
# #############################################################################
# ##                                                                         ##
# ## build_and_flash.ps1                     (c) Wolfram Plettscher 12/2026 ##
# ##                                                                         ##
# #############################################################################

# build_and_flash.ps1 - Build und Flash das ESP32 Projekt

param(
    [string]$Port = "COM10",
    [switch]$OnlyBuild,
    [switch]$OnlyFlash
)

# Farben für Output
$SuccessColor = 'Green'
$ErrorColor = 'Red'
$InfoColor = 'Cyan'

function Write-Success($msg) { Write-Host $msg -ForegroundColor $SuccessColor }
function Write-Error-Custom($msg) { Write-Host "ERROR: $msg" -ForegroundColor $ErrorColor }
function Write-Info($msg) { Write-Host $msg -ForegroundColor $InfoColor }

# 1. Environment vorbereiten
Write-Info "=== Environment Setup ==="
$t = 'C:\Users\Plettscher\.espressif'
$idfPath = 'C:\esp\v6.0\esp-idf'

if (!(Test-Path $t)) { Write-Error-Custom "Tools nicht gefunden: $t"; exit 1 }
if (!(Test-Path $idfPath)) { Write-Error-Custom "IDF nicht gefunden: $idfPath"; exit 1 }

$env:IDF_PATH = $idfPath
$env:IDF_TOOLS_PATH = $t
$env:IDF_PYTHON_ENV_PATH = "$t\python_env\idf6.0_py3.14_env"
$env:PATH = "$t\python_env\idf6.0_py3.14_env\Scripts;$t\tools\ninja\1.12.1;$t\tools\ccache\4.12.1\ccache-4.12.1-windows-x86_64;$t\tools\xtensa-esp-elf\esp-15.2.0_20251204\xtensa-esp-elf\bin;" + $env:PATH

Write-Success "✓ Environment OK"

# 2. Bauen (wenn nicht OnlyFlash)
$ProjectDir = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $ProjectDir "build"
$BinFile = Join-Path $BuildDir "ESP32_Touch_HelloWorld.bin"

if (!$OnlyFlash) {
    Write-Info "`n=== Building (CMake) ==="
    
    # Build-Verzeichnis prüfen
    if (!(Test-Path $BuildDir)) {
        Write-Info "build/ Verzeichnis nicht vorhanden, erstelle es..."
        New-Item -ItemType Directory -Path $BuildDir | Out-Null
    }
    
    # CMake build
    $cmakeBin = "$t\tools\cmake\4.0.3\bin\cmake.exe"
    & $cmakeBin --build $BuildDir --parallel 6
    
    if ($LASTEXITCODE -ne 0) {
        Write-Error-Custom "CMake build fehlgeschlagen"
        exit 1
    }
    
    # Binär-Datei prüfen
    if (!(Test-Path $BinFile)) {
        Write-Error-Custom "Binary nicht gefunden: $BinFile"
        exit 1
    }
    
    $binSize = (Get-Item $BinFile).Length / 1MB
    Write-Success "✓ Build erfolgreich - $([math]::Round($binSize, 2)) MB"
}

# 3. Flashen (wenn nicht OnlyBuild)
if (!$OnlyBuild) {
    Write-Info "`n=== Flashen auf $Port ==="
    
    # Port prüfen
    $availablePorts = [System.IO.Ports.SerialPort]::GetPortNames()
    if ($Port -notin $availablePorts) {
        Write-Error-Custom "Port $Port nicht vorhanden. Verfügbar: $($availablePorts -join ', ')"
        exit 1
    }
    
    Write-Info "Verbinde mit $Port..."
    
    # esptool flashen
    $pythonExe = "$t\python_env\idf6.0_py3.14_env\Scripts\python.exe"
    & $pythonExe -m esptool --chip esp32s3 --port $Port --baud 460800 write-flash `
        --flash-mode dio --flash-freq 80m --flash-size 16MB `
        0x10000 $BinFile
    
    if ($LASTEXITCODE -ne 0) {
        Write-Error-Custom "Flash fehlgeschlagen"
        exit 1
    }
    
    Write-Success "✓ Flash erfolgreich!"
}

Write-Success "`n=== Fertig ==="
