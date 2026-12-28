# 09 - Implement stubs: hal_pc_sdl, hal_esp32_st7789, provider_mock_ws, provider_esp32_ble

Type: task
Status: resolved

Blocked by: 01, 05, 07

Implement stubs: `src/hal/hal_pc_sdl.cpp`, `src/hal/hal_esp32_st7789.cpp` (pin macros per brief), `src/provider/provider_mock_ws.cpp` (reads `DATA_SOURCE_URL`, default `ws://127.0.0.1:8765`), `src/provider/provider_esp32_ble.cpp` (parser registry, `7E A1`/`AA 55` auto-detect, real-parse TODO).

## Comments

## Answer
Created only the four stub files plus `src/provider/provider_esp32_ble.h`:

- `src/provider/provider_esp32_ble.h` — declares `bool bms_ble_registry_process(const uint8_t* data, size_t len, BmsData* out);` (includes `src/model/bms_data.h` for `BmsData`) and the registry state struct `BmsBleRegistryState` (`uint8_t buf[256]` + `size_t len`) used to buffer partial frames.
- `src/provider/provider_esp32_ble.cpp` — registry implementation: auto-detects `7E A1` and `AA 55` headers, accumulates the byte stream into the buffer until a complete frame (2 hdr + 2 len + len payload + 2 checksum bytes) is available (byte-stream reassembly across calls), unknown header → return false with `out` untouched (buffer reset), known header → return true; checksum (sum of all preceding bytes) is verified, bad-checksum frames are dropped; real payload parsing / routing to parser modules is TODO (task 10).
- `src/hal/hal_pc_sdl.cpp` — stub: fixed 320x240 window constants (`HAL_PC_SDL_WINDOW_WIDTH/HEIGHT`), stub `hal_pc_sdl_init` / `hal_pc_sdl_process_events` / `hal_pc_sdl_quit` with TODO for SDL2 init; keyboard mapping contract: left → BTN_1, right → BTN_2, confirm (Enter/Space) → BTN_3.
- `src/hal/hal_esp32_st7789.cpp` — pin macro definitions: `PIN_MOSI`, `PIN_SCLK`, `PIN_CS`, `PIN_DC`, `PIN_RST`, `PIN_BLK`, `PIN_BTN_1/2/3` (values TODO: confirm with PCB vendor).
- `src/provider/provider_mock_ws.cpp` — stub exposing `const char* provider_mock_ws_data_source_url(void);` which returns `DATA_SOURCE_URL` from the environment if set/non-empty, else the default `ws://127.0.0.1:8765`; no connection logic.

No other files created. UI/hal/model untouched per Q6 (new battery boards add parser modules only).
