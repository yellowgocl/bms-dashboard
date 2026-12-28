// BLE parser registry implementation (stubs; real payload parsing is TODO,
// task 10). Auto-detects `7E A1` and `AA 55` frame headers (docs/01-PRD.md §3.5,
// Q6: new battery boards add a parser module only).
#include "src/provider/provider_esp32_ble.h"

static BmsBleRegistryState g_registry; // registry state for buffering partial frames

static bool bms_ble_header_known(uint8_t h0, uint8_t h1) {
    return ((h0 == 0x7E) && (h1 == 0xA1)) || ((h0 == 0xAA) && (h1 == 0x55));
}

// Consume the first complete frame from the registry buffer.
// On a complete, checksum-valid frame: set ok and (TODO task 10) route to the
// matching parser module and parse the payload into *out.
static bool bms_ble_registry_consume_frame(BmsData* out) {
    // TODO(task 10): real-parse the payload per frame type:
    //   - 7E A1: new-version frame layout
    //   - AA 55: legacy frame layout
    // Both route to a parser module; *out is filled from the parsed payload.
    (void)out;
    return true;
}

bool bms_ble_registry_process(const uint8_t* data, size_t len, BmsData* out) {
    // Append the incoming chunk to the buffer.
    for (size_t i = 0; i < len; i++) {
        if (g_registry.len < sizeof(g_registry.buf)) {
            g_registry.buf[g_registry.len++] = data[i];
        }
    }

    bool ok = false;
    for (;;) {
        if (g_registry.len < 2) {
            break; // need at least the 2 header bytes
        }
        if (!bms_ble_header_known(g_registry.buf[0], g_registry.buf[1])) {
            // Unknown frame header: reject; out untouched; reset buffer.
            g_registry.len = 0;
            return false;
        }
        if (g_registry.len < 4) {
            break; // need len_lo / len_hi
        }
        size_t n = (size_t)g_registry.buf[2] | ((size_t)g_registry.buf[3] << 8);
        if (n > sizeof(g_registry.buf)) {
            break; // sanity guard against corrupt length
        }
        size_t total = 4 + n + 2; // hdr(2) + len(2) + payload(n) + checksum(2)
        if (g_registry.len < total) {
            break; // frame incomplete; wait for more bytes (byte-stream reassembly)
        }
        // Frame complete in buffer. Verify checksum: sum of all bytes except
        // the 2 trailing checksum bytes.
        uint16_t sum = 0;
        for (size_t i = 0; i < total - 2; i++) {
            sum += g_registry.buf[i];
        }
        uint16_t wire_sum = (uint16_t)((uint16_t)g_registry.buf[total - 2] |
                                        ((uint16_t)g_registry.buf[total - 1] << 8));
        if (sum != wire_sum) {
            // Checksum mismatch: drop the frame (do not report ok).
            size_t rem = g_registry.len - total;
            for (size_t i = 0; i < rem; i++) {
                g_registry.buf[i] = g_registry.buf[total + i];
            }
            g_registry.len = rem;
            continue;
        }
        // Known header: frame parsed (payload parse is TODO stub).
        ok = bms_ble_registry_consume_frame(out) || ok;
        // Consume the frame: shift any remaining bytes.
        size_t rem = g_registry.len - total;
        for (size_t i = 0; i < rem; i++) {
            g_registry.buf[i] = g_registry.buf[total + i];
        }
        g_registry.len = rem;
    }
    return ok;
}
