# 05 - Scaffold project tree

Type: task
Status: resolved

Blocked by: 01, 02, 03, 04

Scaffold: `platformio.ini`, `src/{ui,model,hal,provider}`, `tools/mock_server`, `include/config.h`. Plan decisions: `[env:esp32s3_prod]` for ESP32 firmware; PC sim built outside PlatformIO (standalone MinGW-w64 + SDL2 + LVGL source).

## Comments

## Answer

Scaffolded project tree (structure only; no source code — tasks 06–09 own src files):

- `platformio.ini` — `[env:esp32s3_prod]` (platform espressif32, board esp32s3, framework arduino; lib_deps lovyanGFX / NimBLE-Arduino / lvgl); documented comment that pc_sim is built outside PlatformIO per plan decision Q2 (no `[env:pc_sim]`).
- `include/config.h` — `DATA_SOURCE_URL "ws://127.0.0.1:8765"` default, overridable via env var `DATA_SOURCE_URL` at runtime (Q5); plus `BMS_MAX_CELLS 24` cell-capacity note (fixed `cell[24]` + `cellCount`, Q3).
- `src/ui/`, `src/model/`, `src/hal/`, `src/provider/` — created with `.gitkeep` placeholders so the directories exist in git.
- `tools/mock_server/` — already existed from ticket 04 (contract tests present); left untouched.
- `test/` and `tools/pc_sim/tests/` — already existed from ticket 04; left untouched.

No other files modified.
