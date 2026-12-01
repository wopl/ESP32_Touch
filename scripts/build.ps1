#Requires -Version 5.0
# #############################################################################
# ##                                                                         ##
# ## build.ps1                               (c) Wolfram Plettscher 12/2026 ##
# ##                                                                         ##
# #############################################################################

<#
.SYNOPSIS
    Build and Flash the ESP32_Touch project
.DESCRIPTION
    This script builds and flashes the ESP32_Touch project using ESP-IDF
.PARAMETER Build
    Build the firmware
.PARAMETER Flash
    Flash the firmware to the device
.PARAMETER Monitor
    Monitor serial output after flashing
.PARAMETER Port
    Serial port (default: COM10)
#>

param(
    [switch]$Build = $false,
    [switch]$Flash = $false,
    [switch]$Monitor = $false,
    [string]$Port = "COM10"
)

# If no flags specified, default to build only
if (-not $Build -and -not $Flash -and -not $Monitor) {
    $Build = $true
}

$ErrorActionPreference = "Stop"
$WarningPreference = "Continue"

# Change to project directory
$ProjectDir = Split-Path -Parent $PSScriptRoot
Push-Location $ProjectDir

Write-Host "
===============================================================
ESP32_Touch Project Build & Flash Script
===============================================================
Project: $ProjectDir
Target Port: $Port
Build: $Build
Flash: $Flash
Monitor: $Monitor
===============================================================
" -ForegroundColor Cyan

# Step 1: Find ESP-IDF installation
Write-Host "`nStep 1: Locating ESP-IDF..." -ForegroundColor Green

$IdfExePath = "$env:USERPROFILE\.espressif\tools\idf-exe\1.0.3\idf.py.exe"
$IdfPath = $null

if (Test-Path $IdfExePath) {
    Write-Host "✓ Found idf.py.exe at: $IdfExePath" -ForegroundColor Green
    
    # Try to get IDF_PATH from environment or settings
    # First check if it's already set
    if ($env:IDF_PATH) {
        $IdfPath = $env:IDF_PATH
        Write-Host "✓ Using IDF_PATH from environment: $IdfPath" -ForegroundColor Green
    } else {
        # Try to find it by looking for the dist folder or checking VS Code extension
        $PossiblePaths = @(
            "$env:USERPROFILE\.espressif\dist\esp-idf*",
            "C:\tools\esp-idf",
            "C:\espressif\esp-idf"
        )
        
        foreach ($Path in $PossiblePaths) {
            $Resolved = Resolve-Path $Path -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($Resolved -and (Test-Path "$($Resolved.Path)\tools\idf.py")) {
                $IdfPath = $Resolved.Path
                Write-Host "✓ Found ESP-IDF at: $IdfPath" -ForegroundColor Green
                break
            }
        }
        
        if (-not $IdfPath) {
            # Last resort: try idf-exe wrapper to auto-locate it
            Write-Host "⚠ ESP-IDF path not found. Attempting to use idf-exe wrapper..." -ForegroundColor Yellow
            $IdfPath = "auto-detect"
        }
    }
}  else {
    Write-Host "✗ Could not find idf.py.exe" -ForegroundColor Red
    Write-Host "  Expected at: $IdfExePath" -ForegroundColor Red
    Pop-Location
    exit 1
}

# Step 2: Build
if ($Build) {
    Write-Host "`nStep 2: Building project..." -ForegroundColor Green
    Write-Host "Running: idf.py.exe build" -ForegroundColor Gray
    
    $BuildEnv = $env:IDF_PATH
    if ($IdfPath -and $IdfPath -ne "auto-detect") {
        $env:IDF_PATH = $IdfPath
    }
    
    & $IdfExePath build
    
    if ($LASTEXITCODE -ne 0) {
        Write-Host "✗ Build failed!" -ForegroundColor Red
        $env:IDF_PATH = $BuildEnv
        Pop-Location
        exit 1
    }
    
    Write-Host "✓ Build completed successfully!" -ForegroundColor Green
    $env:IDF_PATH = $BuildEnv
}

# Step 3: Flash
if ($Flash) {
    Write-Host "`nStep 3: Flashing device..." -ForegroundColor Green
    Write-Host "Port: $Port" -ForegroundColor Gray
    Write-Host "Running: idf.py.exe flash -p $Port" -ForegroundColor Gray
    
    $FlashEnv = $env:IDF_PATH
    if ($IdfPath -and $IdfPath -ne "auto-detect") {
        $env:IDF_PATH = $IdfPath
    }
    
    & $IdfExePath flash -p $Port
    
    if ($LASTEXITCODE -ne 0) {
        Write-Host "✗ Flash failed!" -ForegroundColor Red
        $env:IDF_PATH = $FlashEnv
        Pop-Location
        exit 1
    }
    
    Write-Host "✓ Flash completed successfully!" -ForegroundColor Green
    $env:IDF_PATH = $FlashEnv
}

# Step 4: Monitor
if ($Monitor) {
    Write-Host "`nStep 4: Starting serial monitor..." -ForegroundColor Green
    Write-Host "Port: $Port" -ForegroundColor Gray
    Write-Host "Press Ctrl+C to exit monitor" -ForegroundColor Gray
    Write-Host "Running: idf.py.exe monitor -p $Port" -ForegroundColor Gray
    
    $MonitorEnv = $env:IDF_PATH
    if ($IdfPath -and $IdfPath -ne "auto-detect") {
        $env:IDF_PATH = $IdfPath
    }
    
    & $IdfExePath monitor -p $Port
    
    $env:IDF_PATH = $MonitorEnv
}

Write-Host "`n===============================================================" -ForegroundColor Cyan
Write-Host "✓ Done!" -ForegroundColor Green
Write-Host "===============================================================`n" -ForegroundColor Cyan

Pop-Location
