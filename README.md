# ESP32Touch

ESP32-S3 touch display firmware with weather, clocks, MOBOTIX camera views, and
a NINA warning ticker.

## Current progress

- Four-tile home menu: Weather, Clock, Night, and CAM.
- Weather: two dashboard designs, DWD observations, FHEM room temperatures,
  and raw RGB565 artwork downloaded from Nextcloud.
- Clocks: railroad and aviator designs, plus a bedside clock with adjustable
  backlight. Time is synchronized using NTP.
- NINA: active warnings for Overath, Rösrath, and Lohmar appear in a ticker
  across all screens.
- CAM: JPEG snapshot fetching for Q24 and T24, with tap-to-switch.
- The firmware builds and has been flashed to the device. Both configured
  camera endpoints returned JPEGs in a host-side check; the T24 image and
  camera switching on the display have not been independently verified.

Doorbell detection, SIP calls, two-way audio, door opening, and an automatic
night mode remain goals, not implemented features.

## Documentation

- [User guide](docs/user/ESP32TOUCH_USER_GUIDE.md)
- [Build guideline](docs/development/BUILD_GUIDELINE.md)
- [Original project requirements](docs/requirements/mobotix_t24_waveshare_requirements.md)

## Build

From the project root in an ESP-IDF 6.0.0 environment, run `idf.py build`.
This is the single supported build command; flashing remains a separate
explicit action. See the [build guideline](docs/development/BUILD_GUIDELINE.md).

## Project layout

- `main/`: firmware source and runtime artwork
- `tests/`: host-side tests
- `docs/`: user, development, and requirements documentation
- `backups/` and `device-backup/`: retained recovery material
- `vendor/`: vendor reference material and examples
- `build/` and `managed_components/`: generated local files, ignored by Git

ESP-IDF configuration and the top-level CMake file remain in the project root.
Copy `main/secret_dummy.h` to `main/secret.h` and configure it locally;
`main/secret.h` is ignored by Git.
