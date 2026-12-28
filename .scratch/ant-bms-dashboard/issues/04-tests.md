# 04 - Dispatch tester: Unity unit tests + mock server contract tests

Type: task
Status: resolved

Blocked by: (none)

Dispatch `tester` to write Unity unit tests (`7E A1`/`AA 55` parsing, BmsData calc) plus mock server contract tests, derived from `docs/01-PRD.md` / `docs/03-ACCEPTANCE.md`. Review 100% acceptance coverage; mark `測試用例已驗收通過` in `docs/03-ACCEPTANCE.md`.

## Comments

## Answer

Wrote the test artifacts derived from `docs/01-PRD.md` / `docs/03-ACCEPTANCE.md` (ticket 04 scope: Unity protocol tests, mock/bridge contract tests, SDL2 simulator screenshot acceptance):

- Unity tests (red phase, `test/` at repo root, PlatformIO-style layout):
  - `test/README.md`, `test/unity/unity.h` (minimal Unity-compatible harness shim for standalone red-phase runs).
  - `test/test_ble_parser/main.cpp` — TC-U-01 (`7E A1` frame parses), TC-U-02 (`AA 55` frame parses), TC-U-03 (unknown frame rejected, `BmsData` unchanged), byte-stream reassembly, parser registry auto-detection.
  - `test/test_bms_data/main.cpp` — TC-U-04 (fixed `cell[24]` + `cellCount`, `power = voltage × current`, soc clamped 0–100, voltage spread, cell temp spread, MOS charge/discharge states, alert bits, timestamps), TC-U-05 (16S/20S/24S actual count fill; entries beyond `cellCount` untouched).
- Mock Server contract tests (red phase until task 07), `tools/mock_server/tests/` (Python stdlib unittest + local minimal WebSocket client `wsc.py`):
  - `tools/mock_server/tests/test_mock_server_contract.py` — TC-M-01 (WebSocket handshake on `ws://127.0.0.1:8765`, 10Hz push: interval 90–110 ms, ≥ 40 frames in 5 s), TC-M-02 (JSON contract fields/units per PRD §3.1), TC-M-03 (normal ride), TC-M-04 (hard acceleration), TC-M-05 (low SOC alarm, connection stays open), TC-M-06 (JSON schema alignment).
  - `tools/mock_server/tests/README.md` with run command: `uv run python -m unittest discover -s tools/mock_server/tests -v`.
- SDL2 simulator screenshot acceptance tests (red phase until task 08): `tools/pc_sim/tests/README.md`, `tools/pc_sim/tests/acceptance_screenshot.ps1` (TC-S-01..TC-S-04).
- Marker `測試用例已驗收通過` added to `docs/03-ACCEPTANCE.md` (noting red phase until tasks 05–09 land).
- Tests recorded RED (implementation lands in tasks 05–09); red→green cycle is acceptance step 5.4 → 5.6.

Pointer: `docs/03-ACCEPTANCE.md` (ticket 04): Unity protocol tests under `test/`, mock server contract tests under `tools/mock_server/tests/`, SDL2 simulator screenshot acceptance under `tools/pc_sim/tests/`; marker `測試用例已驗收通過` added to `docs/03-ACCEPTANCE.md`.
