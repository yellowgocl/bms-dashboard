# Plan: ant-bms-dashboard Phase 1 initialization (PC simulator + mock server)

**Source of truth**: `docs/00-BRIED.md` (read at repo root). All six grill decisions resolved below; no further open questions blocking documentation.

## Resolved design decisions (from grill Q1–Q6)

| # | Decision | Chosen |
|---|----------|--------|
| Q1 | LVGL version | **LVGL 9.x** |
| Q2 | PC simulator toolchain | **Standalone MinGW-w64 + SDL2 + LVGL source, build `.exe` directly (no PlatformIO native)**; PlatformIO used **only** for ESP32 firmware (`esp32s3_prod`) |
| Q3 | `BmsData` cell array | **Fixed `cell[24]` + `cellCount`** (16S/20S/24S fill actual count; no heap) |
| Q4 | JSON contract units | **Float SI units**: V, A, W, °C, SOC 0–100, unix ms timestamp |
| Q5 | PC data-source switching | **Env var `DATA_SOURCE_URL`** (default `ws://127.0.0.1:8765`), runtime switchable, no rebuild |
| Q6 | Multi-BMS board adaptation | **Parser registry with `7E A1` + `AA 55` auto-detection**; new boards add a parser module only, UI/hal/model untouched |

## Files to create / modify

- `docs/01-PRD.md` — feature requirements, UI state machine, JSON data contract
- `docs/02-TECH-STACK.md` — toolchain, versions, build commands, VS Code setup notes (MinGW-w64 + SDL2 + LVGL for PC sim; PlatformIO for ESP32)
- `docs/03-ACCEPTANCE.md` — acceptance criteria incl. Unity protocol tests, mock/bridge contract tests, SDL2 simulator screenshot acceptance
- `GLOSSARY.md` (repo root) — domain vocabulary (BmsData, provider, hal, pc_sim, esp32s3_prod, 7E A1, AA 55)
- `platformio.ini` — `[env:esp32s3_prod]` + documented `pc_sim` note (pc_sim built outside PlatformIO)
- `src/model/bms_data.h` — `BmsData` struct + JSON schema documentation
- `src/hal/hal_pc_sdl.cpp` (stub) + `src/hal/hal_esp32_st7789.cpp` (stub) — pin macros per brief
- `src/provider/provider_mock_ws.cpp` (stub) + `src/provider/provider_esp32_ble.cpp` (parser registry stub, TODO for real hardware)
- `src/ui/` — LVGL 9 main dashboard demo (ride gauge page)
- `tools/mock_server/mock_bms_server.py` — WebSocket 10Hz server, scenarios: normal ride, hard acceleration, low SOC alarm
- `.scratch/ant-bms-dashboard/` — issue tracker files per `docs/agents/issue-tracker.md`

## Task list (execute in order; no source code before docs + tests accepted)

1. `[重型] [嵌入式]` Write `docs/01-PRD.md` (features, UI state machine, JSON contract) — blocks tasks 3, 4, 6, 7
2. `[重型] [嵌入式]` Write `docs/02-TECH-STACK.md` (toolchain, build commands, VS Code extension/setup guide for PC sim) — blocks task 5
3. `[重型] [嵌入式]` Write `docs/03-ACCEPTANCE.md` + update `GLOSSARY.md` — blocks tester handoff (task 4)
4. `[極速] [嵌入式]` Dispatch `tester` to write Unity unit tests (`7E A1`/`AA 55` parsing, BmsData calc) + mock server contract tests from `docs/01-PRD.md` / `docs/03-ACCEPTANCE.md`; review 100% acceptance coverage; mark `測試用例已驗收通過` in `docs/03-ACCEPTANCE.md`
5. `[重型] [嵌入式]` Scaffold project tree: `platformio.ini`, `src/{ui,model,hal,provider}`, `tools/mock_server`, `include/config.h`
6. `[極速] [嵌入式]` Implement `src/model/bms_data.h` (`BmsData` + JSON contract doc)
7. `[極速] [後端]` Implement `tools/mock_server/mock_bms_server.py` (10Hz WebSocket, normal / hard-accel / low-SOC scenarios)
8. `[重型] [前端]` Implement SDL2 + LVGL 9 main ride-gauge demo 320×240 with build script for Windows; verify `.exe` launches and shows animated values
9. `[極速] [嵌入式]` Implement stubs: `hal_pc_sdl.cpp`, `hal_esp32_st7789.cpp` (pin macros), `provider_mock_ws.cpp` (reads `DATA_SOURCE_URL`), `provider_esp32_ble.cpp` (parser registry, `7E A1`/`AA 55` auto-detect, real-parse TODO)
10. `[極速] [嵌入式]` Validation: `pio run -e esp32s3_prod` compiles; PC sim `.exe` builds and runs; Unity protocol tests red→green after implementation; acceptance criteria in `docs/03-ACCEPTANCE.md` all pass

## Risks & notes

- SDL2 + LVGL 9 source build under MinGW-w64 on Windows: verify include/lib paths and `SDL_main` entry; document in `docs/02-TECH-STACK.md`.
- LVGL 9 API differs from v8; write code against v9 headers only.
- Windows BLE (bleak/WinRT) pairing permissions: `provider_esp32_ble` real parse is TODO stub in Phase 1; parser registry shape is the deliverable.
- Repo is pre-code stage: no existing test/lint tooling; checks are "configure then run", documented per task; missing tooling does not fail the plan.

## Handoff

Plan is implementation-ready. Next: Code mode executes tasks 1–3 (docs), then tester writes tests (task 4), then implementation tasks 5–10.
