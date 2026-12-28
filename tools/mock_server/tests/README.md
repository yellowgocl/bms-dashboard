# Mock Server contract tests (red phase)

Location: `tools/mock_server/tests/` (Python stdlib only; uses the local minimal WebSocket client `tools/mock_server/tests/wsc.py`).

## Scope (docs/03-ACCEPTANCE.md §3, TC-M-01..TC-M-06)

- WebSocket handshake on `ws://127.0.0.1:8765` + 10Hz push (frame interval 90–110 ms, ≥ 40 frames in 5 s).
- JSON contract per `docs/01-PRD.md` §3.1: `voltage/current/power/soc/cells/cellCount/temps/tempSpread/voltageSpread/mosCharge/mosDischarge/alerts/ts`, float SI units, `soc` in 0–100, `ts` unix ms.
- Scenarios: normal ride, hard acceleration, low SOC alarm.

## Status: RED

The mock server implementation (`tools/mock_server/mock_bms_server.py`) lands in task 07.
Until then `setUpClass` raises (red). Tests are expected red before task 07.

## Run

From repo root (Python 3.12+; stdlib only, no third-party packages):

```
uv run python -m unittest discover -s tools/mock_server/tests -v
```

or without uv:

```
python -m unittest discover -s tools/mock_server/tests -v
```
