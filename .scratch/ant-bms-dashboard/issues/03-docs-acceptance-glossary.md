# 03 - Write docs/03-ACCEPTANCE.md + GLOSSARY.md

Type: task
Status: resolved

Blocked by: 01 (resolved — docs/01-PRD.md written)

## Answer

Wrote `docs/03-ACCEPTANCE.md` (acceptance criteria) and created root `GLOSSARY.md` (domain vocabulary). Acceptance criteria cover: (1) Unity protocol tests — `7E A1`/`AA 55` BLE frame parsing with auto-detection via parser registry, `BmsData` computation (`cell[24]`+`cellCount`, no heap, voltageSpread/power/SOC range checks), unknown-frame rejection, 16S/20S/24S actual-count fill; (2) Mock Server contract tests — WebSocket handshake + 10Hz push, JSON SI-unit schema (voltage/current/power/soc/cells/cellCount/temps/tempSpread/voltageSpread/mosCharge/mosDischarge/alerts/ts), normal ride / hard acceleration / low SOC alarm scenarios, DATA_SOURCE_URL switch consistency; (3) SDL2 simulator screenshot acceptance — PC sim `.exe` builds (MinGW-w64 + SDL2 + LVGL 9, not PlatformIO), launches a precise 320×240 window showing PAGE_HOME with animated values from Mock Server, lv_anim_t smooth transitions, keyboard BTN_1/2/3 page cycling; (4) validation steps — `pio run -e esp32s3_prod` compiles, PC sim `.exe` builds & runs, Unity protocol tests red→green after implementation. Added `GLOSSARY.md` entries: BmsData, provider, hal, pc_sim, esp32s3_prod, 7E A1, AA 55. Added pointer under `## Decisions so far` in map.md.
