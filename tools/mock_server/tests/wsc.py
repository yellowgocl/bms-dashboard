"""Minimal stdlib WebSocket client (RFC 6455) for the mock server contract tests.

Only client (client -> server) frames are used for sending nothing; the mock
server pushes unmasked text frames, so this client only needs to parse
server -> client frames.
"""
import base64
import json
import os
import select
import socket


class HandshakeError(RuntimeError):
    pass


def ws_connect(host="127.0.0.1", port=8765, path="/"):
    """Perform the WebSocket handshake and return a WSConnection."""
    sock = socket.create_connection((host, port), timeout=5.0)
    key = base64.b64encode(os.urandom(16)).decode("ascii")
    request = (
        "GET {path} HTTP/1.1\r\n"
        "Host: {host}:{port}\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: {key}\r\n"
        "Sec-WebSocket-Version: 13\r\n"
        "\r\n"
    ).format(path=path, host=host, port=port, key=key)
    sock.sendall(request.encode("latin-1"))
    buf = b""
    while b"\r\n\r\n" not in buf:
        chunk = sock.recv(1024)
        if not chunk:
            raise HandshakeError("connection closed during handshake")
        buf += chunk
    head = buf.split(b"\r\n\r\n", 1)[0].decode("latin-1")
    status_line = head.split("\r\n", 1)[0]
    if "101" not in status_line:
        raise HandshakeError(status_line)
    return WSConnection(sock)


class WSConnection:
    def __init__(self, sock):
        self.sock = sock
        self.buf = b""

    def _read_more(self, timeout):
        ready, _, _ = select.select([self.sock], [], [], timeout)
        if not ready:
            raise TimeoutError("no data within timeout")
        data = self.sock.recv(4096)
        if not data:
            raise ConnectionError("connection closed")
        self.buf += data

    def recv_frame(self, timeout=1.0):
        """Return (opcode, payload) for the next server->client frame."""
        while True:
            if len(self.buf) >= 2:
                b0 = self.buf[0]
                b1 = self.buf[1]
                opcode = b0 & 0x0F
                masked = b1 & 0x80
                length = b1 & 0x7F
                offset = 2
                if masked:
                    raise ValueError("server frames must not be masked")
                if length == 126:
                    if len(self.buf) < 4:
                        self._read_more(timeout)
                        continue
                    length = int.from_bytes(self.buf[2:4], "big")
                    offset = 4
                elif length == 127:
                    if len(self.buf) < 10:
                        self._read_more(timeout)
                        continue
                    length = int.from_bytes(self.buf[2:10], "big")
                    offset = 10
                if length > 0 and len(self.buf) < offset + length:
                    self._read_more(timeout)
                    continue
                payload = self.buf[offset:offset + length]
                self.buf = self.buf[offset + length:]
                return opcode, payload
            self._read_more(timeout)

    def recv_json(self, timeout=1.0):
        opcode, payload = self.recv_frame(timeout)
        if opcode != 1:  # 1 = text frame
            raise ValueError("expected text frame, got opcode %d" % opcode)
        return json.loads(payload.decode("utf-8"))

    def close(self):
        try:
            self.sock.close()
        except Exception:
            pass
