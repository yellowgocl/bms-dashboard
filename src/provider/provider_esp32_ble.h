// BLE parser registry (docs/01-PRD.md §3.5, Q6 decision).
// Frame wire layout: [hdr0, hdr1] [len_lo, len_hi] [payload (len bytes)]
// [checksum (2 bytes, sum of all preceding bytes)].
#ifndef SRC_PROVIDER_ESP32_BLE_H
#define SRC_PROVIDER_ESP32_BLE_H

#include <stddef.h>
#include <stdint.h>
#include "src/model/bms_data.h"

// Registry state: buffers a partial byte stream until a complete frame is available.
typedef struct {
    uint8_t buf[256]; // partial frame bytes
    size_t len;       // number of buffered bytes
} BmsBleRegistryState;

// Process a chunk of the byte stream. Returns true once a complete,
// known-header frame (7E A1 or AA 55) has been parsed; false while
// frames are incomplete or rejected (out is untouched on rejection).
bool bms_ble_registry_process(const uint8_t* data, size_t len, BmsData* out);

#endif // SRC_PROVIDER_ESP32_BLE_H
