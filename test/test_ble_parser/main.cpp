// RED-phase Unity test: BLE frame parsing (docs/03-ACCEPTANCE.md §2, TC-U-01..TC-U-03).
// Expected implementation headers (tasks 05-09):
//   src/model/bms_data.h        (BmsData struct per docs/01-PRD.md §3.2)
//   src/provider/provider_esp32_ble.h (parser registry with 7E A1 / AA 55 auto-detect, Q6)
//
// Frame wire layout (contract to be finalized with task 09; red phase only):
//   [hdr0, hdr1] [len_lo, len_hi] [payload (len bytes)] [checksum (2 bytes, sum of all preceding bytes)]
#include "unity.h"
#include <cstdint>
#include <cstring>
#include "src/model/bms_data.h"
#include "src/provider/provider_esp32_ble.h"

// Build a frame with the given header bytes and payload; computes the checksum tail.
static void build_frame(uint8_t* buf, uint8_t hdr0, uint8_t hdr1,
                        const uint8_t* payload, size_t n) {
    size_t total = 2 + 2 + n + 2;
    buf[0] = hdr0;
    buf[1] = hdr1;
    buf[2] = (uint8_t)(n & 0xFF);
    buf[3] = 0;
    for (size_t i = 0; i < n; i++) buf[4 + i] = payload[i];
    uint16_t sum = 0;
    for (size_t i = 0; i < total - 2; i++) sum += buf[i];
    buf[total - 2] = (uint8_t)(sum & 0xFF);
    buf[total - 1] = (uint8_t)(sum >> 8);
}

static const uint8_t kPayload[] = {0x01, 0x02, 0x03, 0x04};

void setUp(void) {
    // no-op: registry auto-initializes per call in the expected implementation
}

void tearDown(void) {
    // no-op
}

// TC-U-01: `7E A1` frame header is parsed (auto-detected via the parser registry).
void test_tc_u01_7e_a1_frame_parses(void) {
    uint8_t frame[64];
    build_frame(frame, 0x7E, 0xA1, kPayload, sizeof(kPayload));
    size_t total = 2 + 2 + sizeof(kPayload) + 2;
    BmsData d;
    memset(&d, 0, sizeof(d));
    bool ok = bms_ble_registry_process(frame, total, &d);
    UNITY_TEST_ASSERT_TRUE(ok);
}

// TC-U-02: `AA 55` frame header is parsed (auto-detected via the parser registry).
void test_tc_u02_aa55_frame_parses(void) {
    uint8_t frame[64];
    build_frame(frame, 0xAA, 0x55, kPayload, sizeof(kPayload));
    size_t total = 2 + 2 + sizeof(kPayload) + 2;
    BmsData d;
    memset(&d, 0, sizeof(d));
    bool ok = bms_ble_registry_process(frame, total, &d);
    UNITY_TEST_ASSERT_TRUE(ok);
}

// TC-U-03: unknown frame header is rejected; BmsData stays unchanged.
void test_tc_u03_unknown_frame_rejected(void) {
    uint8_t frame[64];
    build_frame(frame, 0x00, 0x00, kPayload, sizeof(kPayload));
    size_t total = 2 + 2 + sizeof(kPayload) + 2;
    BmsData d;
    memset(&d, 0, sizeof(d));
    bool ok = bms_ble_registry_process(frame, total, &d);
    UNITY_TEST_ASSERT_FALSE(ok);
    // BmsData must remain unchanged (all zeros)
    UNITY_TEST_ASSERT_EQUAL_FLOAT(0.0f, d.voltage);
    UNITY_TEST_ASSERT_EQUAL_FLOAT(0.0f, d.current);
    UNITY_TEST_ASSERT_EQUAL_FLOAT(0.0f, d.power);
    UNITY_TEST_ASSERT_EQUAL_FLOAT(0.0f, d.soc);
    UNITY_TEST_ASSERT_EQUAL_UINT(0, d.cellCount);
}

// Byte-stream reassembly: a frame split across two feed calls is still parsed.
void test_byte_stream_reassembly(void) {
    uint8_t frame[64];
    build_frame(frame, 0x7E, 0xA1, kPayload, sizeof(kPayload));
    size_t total = 2 + 2 + sizeof(kPayload) + 2;
    BmsData d;
    memset(&d, 0, sizeof(d));
    bool ok1 = bms_ble_registry_process(frame, 3, &d);
    UNITY_TEST_ASSERT_FALSE(ok1); // incomplete frame: not yet parsed
    bool ok2 = bms_ble_registry_process(frame + 3, total - 3, &d);
    UNITY_TEST_ASSERT_TRUE(ok2);
}

// Parser registry auto-detection: both known headers route to their parser.
void test_parser_registry_auto_detect(void) {
    uint8_t frame[64];
    build_frame(frame, 0x7E, 0xA1, kPayload, sizeof(kPayload));
    size_t total = 2 + 2 + sizeof(kPayload) + 2;
    BmsData d;
    memset(&d, 0, sizeof(d));
    bool ok = bms_ble_registry_process(frame, total, &d);
    UNITY_TEST_ASSERT_TRUE(ok);

    build_frame(frame, 0xAA, 0x55, kPayload, sizeof(kPayload));
    memset(&d, 0, sizeof(d));
    ok = bms_ble_registry_process(frame, total, &d);
    UNITY_TEST_ASSERT_TRUE(ok);
}

int main() {
    setUp();
    test_tc_u01_7e_a1_frame_parses();
    test_tc_u02_aa55_frame_parses();
    test_tc_u03_unknown_frame_rejected();
    test_byte_stream_reassembly();
    test_parser_registry_auto_detect();
    tearDown();
    UnityHarness::report_summary();
    return UnityHarness::fail_count() == 0 ? 0 : 1;
}
