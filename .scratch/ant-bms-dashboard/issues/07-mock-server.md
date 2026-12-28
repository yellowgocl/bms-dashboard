# 07 - Implement tools/mock_server/mock_bms_server.py

Type: task
Status: resolved

Blocked by: 01

Implement `tools/mock_server/mock_bms_server.py`: WebSocket 10Hz server on `ws://127.0.0.1:8765`, scenarios: normal ride, hard acceleration, low SOC alarm.

## Comments

## Answer
Created `tools/mock_server/mock_bms_server.py` only: stdlib-only (`socket`, `threading`, `json`, `time`, `base64`, `hashlib`) RFC 6455 server on `127.0.0.1:8765`; handshake echoes `Sec-WebSocket-Accept: base64(sha1(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"))`; then serves unmasked server->client text frames (opcode 1) whose payload JSON has exactly the contract keys (voltage/current/power/soc/cells/cellCount/temps/tempSpread/voltageSpread/mosCharge/mosDischarge/alerts/ts), with power = voltage*current, tempSpread = max(temps)-min(temps), voltageSpread = max(cells)-min(cells), cellCount = len(cells) = 16, soc in [0,100], ts unix ms int, alerts int >= 0. A global push loop (daemon thread) sends one frame per connection every 0.1 s (on an absolute 0.1 s send grid). Scenario timeline is per connection (elapsed since that connection's handshake; this is what the contract tests require, since each test's connection must observe its own scenario window): normal [0,4) V=14.0, I=-5.0, soc = 100-0.5t, cells 8x3.4 + 8x3.5, temps [38.5, 39.0, 40.2], alerts 0; hard accel [4,6) V=12.0 (dips below normal voltage), I=-30.0 (|current| > 1.5x baseline), soc constant 98.0, alerts 0; low SOC [6, inf) V=14.5 (> normal voltage so voltage recovers), I=-2.0, soc=10.0 (<20), alerts=1.
