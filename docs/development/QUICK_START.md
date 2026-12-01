# Quick build and flash reference

See the [build guide](./BUILD_AND_FLASH_GUIDE.md) for the tested Windows
environment setup and application-only flash procedure.

From the repository root in an initialized ESP-IDF environment:

```powershell
idf.py build
idf.py -p COM10 flash
idf.py -p COM10 monitor
```

Replace `COM10` with the actual port. `idf.py flash` writes the configured
bootloader, partition table, and application. The build guide also describes
an application-only update for an already provisioned device.

Alternatively, use the ESP-IDF VS Code extension's Build, Flash, and Monitor
commands after configuring the extension. A successful flash verifies the
written data and resets the device.
