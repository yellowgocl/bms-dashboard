# Spec: ant-bms-dashboard Phase 1 initialization (PC simulator + mock server)

Source of truth: the plan at `.kilo/plans/1798481850000-ant-bms-dashboard-phase1-init.md`.
Requirements source: `docs/00-BRIED.md`.

Phase 1 delivers, in order:

1. Domain docs: `docs/01-PRD.md`, `docs/02-TECH-Stack.md`, `docs/03-ACCEPTANCE.md`, `GLOSSARY.md`.
2. Test-first artifacts: Unity unit tests (BLE frame parsing, `BmsData` calc) and mock server contract tests, written by the tester before implementation (red → green).
3. Scaffolding: `platformio.ini`, `src/{ui,model,hal,provider}`, `tools/mock_server`, `include/config.h`.
4. Core code: `src/model/bms_data.h`, `tools/mock_server/mock_bms_server.py`, SDL2 + LVGL 9 PC simulator demo (320×240), HAL/provider stubs, `src/ui/` LVGL demo.
5. Validation: `pio run -e esp32s3_prod`, PC sim `.exe` build/run, Unity protocol tests red→green, all acceptance criteria pass.

Resolved grill decisions: LVGL 9.x; PC sim = standalone MinGW-w64 + SDL2 + LVGL source (`.exe` directly, PlatformIO only for ESP32); `BmsData` = fixed `cell[24]` + `cellCount`; JSON contract in float SI units (V, A, W, °C, SOC 0–100, unix ms timestamp); PC data source switchable via env var `DATA_SOURCE_URL` (default `ws://127.0.0.1:8765`); parser registry with `7E A1` + `AA 55` auto-detection.

## Tasks

See `issues/` for the ten ordered tickets (01 docs → 10 validation).
