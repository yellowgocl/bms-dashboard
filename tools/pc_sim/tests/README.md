# SDL2 simulator screenshot acceptance (red phase)

Location: `tools/pc_sim/tests/`.

## Scope (docs/03-ACCEPTANCE.md §4, TC-S-01..TC-S-04)

- TC-S-01: `pc_sim.exe` build (MinGW-w64 + SDL2 + LVGL 9, not PlatformIO).
- TC-S-01b: window size exactly 320×240; screenshot of the window client area.
- TC-S-02: default page `PAGE_HOME` with core numbers (power W / current A, voltage V, SOC %) and status bar (BLE connection, MOS states, highest cell temp) driven by Mock Server data.
- TC-S-03: smooth value transitions (lv_anim_t), 60 fps target, page transitions / alert banner animations.
- TC-S-04: keyboard BTN_1/BTN_2/BTN_3 page cycling (`PAGE_HOME -> PAGE_CELLS -> PAGE_TEMP_ALERT -> PAGE_HOME`).
- Architecture compliance: `src/ui/` contains no ESP32 hardware headers.

## Status: RED

The PC sim sources, LVGL 9 sources, and build script land in task 08.
Until then `pc_sim.exe` does not exist and the script reports red.

## Run

From repo root:

```
powershell -File tools/pc_sim/tests/acceptance_screenshot.ps1 -RepoRoot .
```
