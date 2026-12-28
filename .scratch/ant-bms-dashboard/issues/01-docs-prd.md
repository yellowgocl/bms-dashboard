# 01 - Write docs/01-PRD.md

Type: task
Status: resolved

Blocked by: (none)

Write `docs/01-PRD.md`: feature requirements, UI state machine, JSON data contract. Source of truth: `.kilo/plans/1798481850000-ant-bms-dashboard-phase1-init.md` and `docs/00-BRIED.md`. Resolved grill decisions Q1–Q6 apply (LVGL 9.x, `BmsData` fixed `cell[24]` + `cellCount`, float SI JSON units V/A/W/°C/SOC 0–100, unix ms timestamp, `DATA_SOURCE_URL` env var, parser registry with `7E A1`/`AA 55` auto-detection).

## Comments

## Answer
Wrote `docs/01-PRD.md` matching `docs/00-BRIED.md` style (Chinese prose, `## N.` sections, tables, `---` separators, `>` callout). Contents: (1) feature requirements — ESP32-S3-N8R2/N16R8 + 320×240 IPS ST7789V SPI, BLE to ANT BMS, real-time battery data (total voltage/current/power/SOC, per-cell `cell[24]`+`cellCount` 16S/20S/24S, per-series voltage distribution, multi-probe temps + cell temp spread, MOS states, protection alert bits, animated UI), (2) UI state machine — pages `PAGE_HOME`/`PAGE_CELLS`/`PAGE_TEMP_ALERT`, BTN_1/BTN_2/BTN_3 mapping, state transitions, `lv_anim_t` animations, alert banner behavior, (3) JSON data contract — float SI units (V, A, W, °C, SOC 0–100, unix ms `ts`), `BmsData` fixed `cell[24]`+`cellCount` no heap, provider switch via env var `DATA_SOURCE_URL` (default `ws://127.0.0.1:8765`), parser registry with `7E A1` + `AA 55` auto-detection. All grill decisions Q1–Q6 applied and locked.
