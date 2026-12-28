# 02 - Write docs/02-TECH-Stack.md

Type: task
Status: resolved

Blocked by: (none)

Write `docs/02-TECH-Stack.md`: toolchain, versions, build commands, VS Code setup notes (MinGW-w64 + SDL2 + LVGL for PC sim; PlatformIO for ESP32).

## Comments

## Answer
Wrote `docs/02-TECH-Stack.md`: toolchain (Windows 11, PlatformIO Core, LVGL 9.x, MinGW-w64 + SDL2 + LVGL source for PC sim `.exe` built directly without PlatformIO; PlatformIO only for ESP32), NimBLE-Arduino, LovyanGFX + ST7789V on ESP32, Python (`uv`) mock server / bleak bridge. Build commands: `pio run -e esp32s3_prod` (+ `-t upload`, `pio device monitor`) for ESP32 firmware; PC sim compiled directly with `gcc`/`g++` linking SDL2 + LVGL into `pc_sim.exe` (no `[env:pc_sim]`). VS Code setup: recommended extensions (C/C++, Python, PlatformIO IDE, CMake Tools optional), MinGW-w64 via MSYS2 with SDL2 dev packages on PATH, `c_cpp_properties.json` include paths, `launch.json` with `DATA_SOURCE_URL`.
