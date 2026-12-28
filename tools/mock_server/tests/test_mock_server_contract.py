"""Mock Server contract tests (TC-M-01..TC-M-06) per docs/01-PRD.md §3 (JSON data contract)
and docs/03-ACCEPTANCE.md §3 (Mock Server contract tests).

Run (from repo root):
    uv run python -m unittest discover -s tools/mock_server/tests -v
"""
import os
import socket
import subprocess
import sys
import time
import unittest

from wsc import ws_connect

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
SERVER_PATH = os.path.join(REPO_ROOT, "tools", "mock_server", "mock_bms_server.py")
HOST, PORT = "127.0.0.1", 8765

CONTRACT_KEYS = {
    "voltage", "current", "power", "soc", "cells", "cellCount", "temps",
    "tempSpread", "voltageSpread", "mosCharge", "mosDischarge", "alerts", "ts",
}


def _is_number(v):
    return type(v) in (int, float)


def validate_frame(obj, context="frame"):
    """Validate one JSON frame against the PRD §3.1 contract."""
    assert isinstance(obj, dict), "%s: not a JSON object" % context
    missing = CONTRACT_KEYS - set(obj.keys())
    assert not missing, "%s: missing contract fields: %s" % (context, missing)
    extra = set(obj.keys()) - CONTRACT_KEYS
    assert not extra, "%s: unexpected contract fields: %s" % (context, extra)

    for f in ("voltage", "current", "power", "soc", "tempSpread", "voltageSpread"):
        assert _is_number(obj[f]), "%s: %s must be a float" % (context, f)
    assert obj["voltage"] > 0, "%s: voltage must be > 0" % context

    # soc in 0..100
    assert 0.0 <= obj["soc"] <= 100.0, "%s: soc out of range: %r" % (context, obj["soc"])

    # cells: list of floats, length == cellCount, cellCount in (16, 20, 24)
    cells = obj["cells"]
    assert isinstance(cells, list), "%s: cells must be a list" % context
    assert all(_is_number(c) for c in cells), "%s: cells entries must be numbers" % context
    cell_count = obj["cellCount"]
    assert type(cell_count) is int, "%s: cellCount must be an int" % context
    assert cell_count in (16, 20, 24), "%s: cellCount must be 16/20/24, got %r" % (context, cell_count)
    assert len(cells) == cell_count, "%s: len(cells) %d != cellCount %d" % (context, len(cells), cell_count)

    # temps: list of floats
    temps = obj["temps"]
    assert isinstance(temps, list), "%s: temps must be a list" % context
    assert all(_is_number(t) for t in temps), "%s: temps entries must be numbers" % context

    # tempSpread = max(temps) - min(temps)
    expected_temp_spread = max(temps) - min(temps)
    assert abs(obj["tempSpread"] - expected_temp_spread) < 1e-6, (
        "%s: tempSpread %r != max-min %r" % (context, obj["tempSpread"], expected_temp_spread))

    # voltageSpread = max(cells) - min(cells)
    expected_v_spread = max(cells) - min(cells)
    assert abs(obj["voltageSpread"] - expected_v_spread) < 1e-6, (
        "%s: voltageSpread %r != max-min %r" % (context, obj["voltageSpread"], expected_v_spread))

    # mosCharge / mosDischarge: bools
    assert type(obj["mosCharge"]) is bool, "%s: mosCharge must be bool" % context
    assert type(obj["mosDischarge"]) is bool, "%s: mosDischarge must be bool" % context

    # alerts: uint bitmask (int)
    assert type(obj["alerts"]) is int, "%s: alerts must be int" % context
    assert obj["alerts"] >= 0, "%s: alerts must be >= 0" % context

    # ts: unix ms integer
    assert type(obj["ts"]) is int, "%s: ts must be an int" % context
    now_ms = time.time() * 1000.0
    assert abs(obj["ts"] - now_ms) < 60000, "%s: ts not a unix ms timestamp: %r" % (context, obj["ts"])

    # power = voltage * current (float SI units)
    expected_power = obj["voltage"] * obj["current"]
    assert abs(obj["power"] - expected_power) < max(1e-3, abs(expected_power) * 1e-3), (
        "%s: power %r != voltage*current %r" % (context, obj["power"], expected_power))


class MockServerContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not os.path.isfile(SERVER_PATH):
            raise RuntimeError("RED phase: mock server not implemented: %s" % SERVER_PATH)
        cls.proc = subprocess.Popen([sys.executable, SERVER_PATH])
        deadline = time.time() + 5
        while time.time() < deadline:
            try:
                socket.create_connection((HOST, PORT), timeout=0.2).close()
                break
            except OSError:
                if cls.proc.poll() is not None:
                    raise RuntimeError("mock server exited early")
                time.sleep(0.1)
        else:
            cls.proc.kill()
            raise RuntimeError("mock server did not start on %s:%d" % (HOST, PORT))

    @classmethod
    def tearDownClass(cls):
        proc = getattr(cls, "proc", None)
        if proc is not None:
            proc.terminate()
            try:
                proc.wait(timeout=2)
            except subprocess.TimeoutExpired:
                proc.kill()

    def setUp(self):
        self.ws = ws_connect(HOST, PORT)
        self.addCleanup(self.ws.close)

    def collect_frames(self, seconds):
        frames = []
        start = time.monotonic()
        while time.monotonic() - start < seconds:
            try:
                obj = self.ws.recv_json(timeout=0.5)
            except TimeoutError:
                continue
            frames.append(obj)
        return frames

    # TC-M-01: WebSocket handshake + 10Hz push (frame interval 90-110 ms, >= 40 frames in 5 s)
    def test_handshake_and_10hz_push(self):
        stamps = []
        start = time.monotonic()
        while time.monotonic() - start < 5.0:
            try:
                self.ws.recv_json(timeout=0.5)
                stamps.append(time.monotonic())
            except TimeoutError:
                pass
        self.assertGreaterEqual(len(stamps), 40, "expected >= 40 frames in 5s, got %d" % len(stamps))
        for a, b in zip(stamps, stamps[1:]):
            dt = b - a
            self.assertTrue(0.09 <= dt <= 0.11, "frame interval %.3fs outside 90-110 ms" % dt)

    # TC-M-02: JSON contract fields and units (float SI)
    def test_json_contract_fields_and_units(self):
        obj = self.ws.recv_json(timeout=2.0)
        validate_frame(obj, context="contract")

    # TC-M-03: normal ride scenario
    def test_normal_ride_scenario(self):
        frames = self.collect_frames(5.0)
        self.assertGreaterEqual(len(frames), 5)
        for i, obj in enumerate(frames):
            validate_frame(obj, context="normal frame %d" % i)
            # discharge: current negative, power negative, power = voltage * current
            self.assertLess(obj["current"], 0.0, "normal ride: current must be negative")
            self.assertLess(obj["power"], 0.0, "normal ride: power must be negative")
            self.assertAlmostEqual(obj["power"], obj["voltage"] * obj["current"], delta=max(1e-3, abs(obj["power"]) * 1e-3))
            # no alerts in normal ride
            self.assertEqual(obj["alerts"], 0)
        # soc slowly decreases (non-increasing within tolerance)
        socs = [f["soc"] for f in frames]
        for a, b in zip(socs, socs[1:]):
            self.assertGreaterEqual(b, a - 0.5, "soc should decrease slowly (non-increasing)")

    # TC-M-04: hard acceleration scenario (large current, voltage dip, recovery)
    def test_hard_acceleration_scenario(self):
        frames = self.collect_frames(7.0)
        self.assertGreaterEqual(len(frames), 5)
        baseline_mag = max(abs(f["current"]) for f in frames[: max(1, len(frames) // 2)])
        baseline_vmin = min(f["voltage"] for f in frames[: max(1, len(frames) // 2)])
        # some frame with much larger |current|
        big = [f for f in frames if abs(f["current"]) > baseline_mag * 1.5]
        self.assertTrue(big, "hard acceleration: no frame with |current| > 1.5x baseline")
        for f in big:
            validate_frame(f, context="accel frame")
        # voltage dips below baseline min during the acceleration window
        for f in big:
            self.assertLess(f["voltage"], baseline_vmin, "accel frame: voltage should dip")
        # voltage recovers after the acceleration window
        self.assertTrue(any(f["voltage"] > baseline_vmin for f in frames),
                        "accel scenario: voltage should recover after acceleration")

    # TC-M-05: low SOC alarm scenario (soc < 20, alerts set, connection stays open)
    def test_low_soc_alarm_scenario(self):
        frames = self.collect_frames(8.0)
        low = [f for f in frames if f["soc"] < 20.0]
        self.assertTrue(low, "low SOC: no frame with soc < 20")
        for f in low:
            validate_frame(f, context="low soc frame")
            self.assertNotEqual(f["alerts"], 0, "low SOC: alerts must be set")
        # connection still open: receive another frame
        extra = self.ws.recv_json(timeout=2.0)
        validate_frame(extra, context="post-alarm frame")

    # TC-M-06: mock server JSON schema/units match the contract (real_ble_bridge alignment)
    def test_mock_server_json_schema_alignment(self):
        obj = self.ws.recv_json(timeout=2.0)
        validate_frame(obj, context="schema alignment frame")
        self.assertIsInstance(obj, dict)


if __name__ == "__main__":
    unittest.main()
