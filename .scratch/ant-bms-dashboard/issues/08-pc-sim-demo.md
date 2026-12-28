# 08 - Implement SDL2 + LVGL 9 main ride-gauge demo

Type: task
Status: resolved

Blocked by: 01, 05, 06, 07, 09

Implement the 320×240 main ride-gauge LVGL 9 demo (PC sim, MinGW-w64 + SDL2 build, Windows `.exe`, keyboard left/confirm mapping physical buttons). One set of UI code reused by ESP32 target.

## Comments

## Answer
Implemented task 08 (PC simulator LVGL 9 ride-gauge demo).

Files created:
- src/ui/ui_demo.h        : public API (ui_demo_init/update/page_next/page_prev/quit), page enum (PAGE_HOME default, PAGE_CELLS, PAGE_TEMP_ALERT).
- src/ui/ui_demo.cpp      : LVGL 9 UI. PAGE_HOME big digits (power W, current A colored charge=green / discharge=orange per PRD §1.3, voltage V, SOC % + bar), status bar (BLE dot, CHG/DIS MOS indicators, Tmax °C, ≈ Ah / km range estimate), PAGE_CELLS / PAGE_TEMP_ALERT stub pages, 200 ms cross-fade via lv_anim_t on screen opacity, protection alerts force PAGE_TEMP_ALERT with red banner. All values driven by BmsData (src/model/bms_data.h) via ui_demo_update(); numerics chase targets via lv_anim_t (400 ms ease-in-out). No ESP32 / BLE headers in src/ui/.
- src/ui/pc_sim_main.cpp  : SDL_main entry, SDL2 320x240 window + renderer + RGB565 texture, LVGL 9 display + software draw buffer + flush_cb, main loop (16 ms tick, lv_timer_handler, LEFT/RIGHT/ENTER = BTN_1/2/3 per docs/00-BRIED §3.1). Links the ticket-09 stubs (hal_pc_sdl_*, provider_mock_ws_data_source_url). DATA_SOURCE_URL is logged; provider is a stub (no WS connect/recv yet) so the demo runs a simulated sweeping BmsData waveform until WS wiring lands (marked TODO).
- tools/pc_sim/build_pc_sim.bat: repo-root runnable MinGW-w64 build. LVGL_ROOT (env or default third_party/lvgl) and SDL2_ROOT (env or default C:\msys64\mingw64); validates g++, LVGL 9 headers/lv_conf.h, SDL2 include/lib; compiles pc_sim_main.cpp + ui_demo.cpp + hal_pc_sdl.cpp + provider_mock_ws.cpp + LVGL 9 sources; links -lSDL2main -lSDL2 -lmingw32 -mwindows -> pc_sim.exe.

Environment limitation (verified in this worktree): no MinGW-w64 toolchain (g++ absent from PATH; C:\msys64\mingw64 absent), no SDL2, no LVGL 9 sources (third_party/ empty). pc_sim.exe could not be built or executed here; every LVGL/SDL integration point is marked TODO(LVGL) with exact required paths, and build_pc_sim.bat fails fast with a precise missing-piece message. Acceptance (TC-S-01..TC-S-04: build, exact 320x240 window, PAGE_HOME with animated values driven by Mock Server data, lv_anim_t smoothing, BTN_1/2/3 page cycling) is deferred to an environment with MinGW-w64 + SDL2 + LVGL 9.
