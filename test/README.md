# Unity tests (red phase)

Location: repo root `test/` (PlatformIO-style layout: `test/test_<name>/main.cpp`).

## Scope

- `test/test_ble_parser/` — BLE frame parsing: `7E A1` / `AA 55` frame headers, frame validation, unknown-frame rejection, byte-stream reassembly, parser registry auto-detection (TC-U-01..TC-U-03).
- `test/test_bms_data/` — `BmsData` computation: fixed `cell[24]` + `cellCount` (16S/20S/24S actual count, no heap), voltage/current/power/SOC computation, voltage spread, cell temperature spread, MOS charge/discharge states, alert bits, timestamps (TC-U-04..TC-U-05).

Expected interface (provided by tasks 05–09):
- `src/model/bms_data.h` (task 06)
- `src/provider/provider_esp32_ble.h` / `src/provider/provider_esp32_ble.cpp` (task 09)

## Status: RED

The tests are red on purpose: the implementation headers do not exist yet, so the
tests do not compile / fail (see `docs/03-ACCEPTANCE.md` step 5.4: Unity protocol
tests red before implementation, green after).

## Run

Minimal standalone harness (red phase; uses the local `test/unity/unity.h` shim):

```
g++ -std=c++17 -I test/unity test/test_ble_parser/main.cpp -o test/test_ble_parser/test_ble_parser.exe
g++ -std=c++17 -I test/unity test/test_bms_data/main.cpp -o test/test_bms_data/test_bms_data.exe
```

Expected red-phase result: compile fails (missing `src/model/bms_data.h` /
`src/provider/provider_esp32_ble.h`).

After task 05 scaffolds the tree, run with PlatformIO (once `platformio.ini`
with `[env:native]` / `framework = unity` lands):

```
pio test
```

## Later

- After tasks 05–09, the tests should go green: `pio test` (or the g++ command above).
- The `test/unity/unity.h` shim is replaced by the real Unity framework when
  PlatformIO config lands.
