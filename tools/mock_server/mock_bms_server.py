"""Mock BMS WebSocket server (task 07).

Stdlib-only (socket, threading, json, time, base64, hashlib) RFC 6455
server on 127.0.0.1:8765. Serves unmasked server->client text frames
(opcode 1) carrying JSON payloads that follow the docs/01-PRD.md §3.1
data contract exactly.

Scenarios (per connection, elapsed since that connection's handshake):
  - normal   [0, 4):  discharge (V=14.0, I=-5.0), soc slowly decreasing
  - accel    [4, 6):  hard acceleration (V=12.0, I=-30.0), voltage dips
  - low SOC  [6, ...): low battery (V=14.5, I=-2.0, soc=10.0), alerts=1
"""
import base64
import hashlib
import json
import socket
import threading
import time

HOST = "127.0.0.1"
PORT = 8765
GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"

# Phase boundaries (seconds since the connection's handshake completion).
NORMAL_END = 4.0
ACCEL_END = 6.0

# Shared state: active connections + a global push loop.
_conns = set()
_conns_lock = threading.Lock()


class _Conn(object):
    def __init__(self, sock):
        self.sock = sock
        self.start = time.monotonic()


def build_frame(elapsed):
    """Build one contract frame for the scenario active at `elapsed`."""
    if elapsed < NORMAL_END:
        voltage = 14.0
        current = -5.0
        soc = max(0.0, min(100.0, 100.0 - 0.5 * elapsed))
        alerts = 0
    elif elapsed < ACCEL_END:
        voltage = 12.0
        current = -30.0
        soc = 98.0  # constant across the acceleration phase
        alerts = 0
    else:
        voltage = 14.5
        current = -2.0
        soc = 10.0
        alerts = 1
    cells = [3.4] * 8 + [3.5] * 8
    temps = [38.5, 39.0, 40.2]
    frame = {
        "voltage": voltage,
        "current": current,
        "power": voltage * current,
        "soc": soc,
        "cells": cells,
        "cellCount": len(cells),
        "temps": temps,
        "tempSpread": max(temps) - min(temps),
        "voltageSpread": max(cells) - min(cells),
        "mosCharge": False,
        "mosDischarge": True,
        "alerts": alerts,
        "ts": int(time.time() * 1000),
    }
    return frame


def encode_frame(payload):
    """Encode a dict payload as an unmasked text frame (opcode 1)."""
    data = json.dumps(payload).encode("utf-8")
    n = len(data)
    if n < 126:
        return bytes([0x81, n]) + data
    if n < 65536:
        return bytes([0x81, 126]) + n.to_bytes(2, "big") + data
    return bytes([0x81, 127]) + n.to_bytes(8, "big") + data


def handle_handshake(sock):
    """Perform the RFC 6455 handshake; return True on success."""
    buf = b""
    while b"\r\n\r\n" not in buf:
        chunk = sock.recv(4096)
        if not chunk:
            return False
        buf += chunk
    head = buf.split(b"\r\n\r\n", 1)[0].decode("latin-1")
    key = None
    for line in head.split("\r\n"):
        if line.lower().startswith("sec-websocket-key:"):
            key = line.split(":", 1)[1].strip()
            break
    if not key:
        return False
    accept = base64.b64encode(
        hashlib.sha1((key + GUID).encode("ascii")).digest()
    ).decode("ascii")
    resp = (
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: %s\r\n"
        "\r\n" % accept
    )
    sock.sendall(resp.encode("latin-1"))
    return True


def serve_connection(sock):
    """Handshake one accepted connection and register it for pushing."""
    try:
        if not handle_handshake(sock):
            sock.close()
            return
        conn = _Conn(sock)
        with _conns_lock:
            _conns.add(conn)
    except OSError:
        try:
            sock.close()
        except OSError:
            pass


def _sleep_until(target):
    """Block until `target`.

    The host clock has ~16 ms granularity, so sliced sleeps drift the send
    grid off 0.1 s and the frame-interval assertion (90-110 ms) fails.
    Poll with short sleeps to avoid overshooting the target.
    """
    while time.monotonic() < target:
        time.sleep(0.002)


def push_loop():
    """Global push loop: send one frame every 0.1s to every connection."""
    next_send = time.monotonic() + 0.1
    while True:
        _sleep_until(next_send)
        with _conns_lock:
            snapshot = list(_conns)
        now = time.monotonic()
        for conn in snapshot:
            elapsed = now - conn.start
            try:
                conn.sock.sendall(encode_frame(build_frame(elapsed)))
            except OSError:
                with _conns_lock:
                    _conns.discard(conn)
                try:
                    conn.sock.close()
                except OSError:
                    pass
                print("[Mock BMS] Client disconnected")
        next_send = max(next_send + 0.1, time.monotonic())


def main():
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind((HOST, PORT))
    srv.listen(64)
    srv.settimeout(0.5)  # 讓 Windows 下的 Ctrl+C 能正常中斷 accept()

    print(f"[Mock BMS] WebSocket server listening on ws://{HOST}:{PORT} (Ctrl+C to stop)")
    threading.Thread(target=push_loop, daemon=True).start()

    try:
        while True:
            try:
                sock, addr = srv.accept()
                print(f"[Mock BMS] Client connected from {addr}")
                threading.Thread(target=serve_connection, args=(sock,), daemon=True).start()
            except socket.timeout:
                continue
    except KeyboardInterrupt:
        print("\n[Mock BMS] Shutting down...")
    finally:
        srv.close()

if __name__ == "__main__":
    main()
