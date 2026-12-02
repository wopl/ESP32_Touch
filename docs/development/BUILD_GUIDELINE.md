# ESP32_Touch Build Guideline

This is the single authoritative build and flash procedure for this project.
If another project document describes a different procedure, correct that
document; do not treat it as an alternative.

## Project baseline

- Board and target: ESP32-S3-Touch-LCD-4B, `esp32s3`.
- Framework: ESP-IDF 6.0.0 with FreeRTOS.
- Build system: the ESP-IDF-supported CMake integration.
- The single build entry point is `idf.py build`, run from the project root
  in an ESP-IDF 6.0.0 environment.

The documented local toolchain baseline is ESP-IDF 6.0.0, Xtensa ESP-ELF
compiler `esp-15.2.0_20251204`, CMake 4.0.3, and Ninja 1.12.1. Change these
versions deliberately and update this guideline with the same change.

## The only supported build workflow

1. Open a shell with the ESP-IDF 6.0.0 environment active and change to the
   project root.
2. Run `idf.py build`. This is the same command for incremental builds and
   builds after a clean; ESP-IDF's build system rebuilds what is required.
3. Continue only when the command succeeds. The firmware image is
   `build/ESP32Touch.bin`.
4. To flash, connect the board, select its port with **ESP-IDF: Select Port**
   if needed, then run **ESP-IDF: Flash**.
5. To inspect serial output, run **ESP-IDF: Monitor**.

Build, flash, and monitor are separate actions. Never flash after a failed
build, never use a previous image as if it came from the failed build, and do
not use the combined **Build Flash Monitor** command.

Do not build or flash this project through CMake Tools, PlatformIO, other
scripts, direct CMake commands, or manual `esptool` commands. The ESP-IDF
extension may be used to configure the shell environment, but it does not
provide a separate build entry point.

If a build fails, fix the reported cause and repeat `idf.py build`. Use
`idf.py fullclean` only when stale generated state needs to be removed, then
repeat the same `idf.py build` command.

## Build definition and versioning

The build definition and its inputs belong in Git alongside the firmware:

- root and component `CMakeLists.txt`
- `sdkconfig` and `sdkconfig.defaults`
- `partitions.csv`
- `dependencies.lock`
- tests

Use the single `idf.py build` invocation documented above; do not add a
VS Code custom task or helper-script wrapper as another build entry point.
ESP-IDF installation settings are machine configuration, not a second project
build definition. No VS Code custom task, helper script, CI server, or runner
is required for a local build. Unattended CI triggers are not part of this
workflow.

## Tests, secrets, and artifacts

- Host-side tests exist under `tests/`, but are not yet part of the regular
  firmware build.
- `main/secret.h` is local and Git-ignored. Do not expose its values in build
  logs or publish firmware containing real credentials.
- Do not commit generated `build/` output, toolchain caches, or firmware images
  to Git.
- Firmware artifact storage, including a possible JFrog Artifactory
  integration, is a separate decision.

## Known gaps

- The tests are not integrated into the regular build.
