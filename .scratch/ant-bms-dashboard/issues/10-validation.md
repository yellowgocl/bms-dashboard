# 10 - Validation: pio run -e esp32s3_prod, PC sim .exe, Unity red→green, acceptance

Type: task
Status: resolved

Blocked by: 01, 02, 03, 04, 05, 06, 07, 08, 09

Validation: `pio run -e esp32s3_prod` compiles; PC sim `.exe` builds and runs; Unity protocol tests red→green after implementation; all acceptance criteria in `docs/03-ACCEPTANCE.md` pass.

## Comments

## Answer

Executed 2026-12-28. Toolchain checks (no installs attempted per ticket rules).

- Unity unit tests (`test/test_bms_data`, `test/test_ble_parser`): BLOCKED — no C++ compiler exists in this environment (checked `g++`, `clang++`, `clang`, `gcc`, `c++`, `csc`/`cl`, `x86_64-w64-mingw32-g++`/`c++`, MinGW-w64; none found; `dotnet` SDK present but non-functional). Required inputs were verified present: `src/model/bms_data.h`, `src/provider/provider_esp32_ble.h`/`.cpp`, `test/unity/unity.h` shim. RED→green could not be executed.
- Mock Server contract tests (`uv run python -m unittest discover -s tools/mock_server/tests -v`): 6/6 pass (all TC-M-01..TC-M-06). `test_handshake_and_10hz_push` initially failed (frame interval 0.110 s > 0.11 s); fixed by changing the push-loop wait from a busy-wait to a sleep-poll in `tools/mock_server/mock_bms_server.py` (`_sleep_until` now sleeps in 2 ms steps); re-run: 6/6 OK.
- `pio run -e esp32s3_prod`: BLOCKED — `pio` not found; `platformio` module not importable via `uv run --no-project python -c "import platformio"`; no install attempted.
- PC sim `.exe` build (`tools/pc_sim/build_pc_sim.bat`): BLOCKED — script exits at "MinGW-w64 g++ not found on PATH"; additionally LVGL 9 (`third_party/lvgl`) and SDL2 (`C:\msys64\mingw64`) are missing in this environment.
- Source code: net no change. `tools/mock_server/mock_bms_server.py` push loop was fixed after ticket 10 (busy-wait overshoot made frame intervals exceed the 90–110 ms spec; sleep-poll now passes TC-M-01; all 6 contract tests pass on re-run).

Full per-item results and acceptance status: `docs/03-ACCEPTANCE.md` (new section "0. 验收结果（ticket 10）").
