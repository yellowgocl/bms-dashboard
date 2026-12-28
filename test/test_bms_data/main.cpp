// RED-phase Unity test: BmsData computation (docs/03-ACCEPTANCE.md §2, TC-U-04..TC-U-05).
// Expected implementation header (task 06): src/model/bms_data.h (BmsData struct).
//
// BmsData contract (docs/01-PRD.md §3.2):
//   fixed float cell[24] + uint8_t cellCount (16S/20S/24S fill actual count, no heap)
//   derived: power = voltage * current, voltageSpread = max(cell[0..cellCount-1]) - min(...),
//   tempSpread = max(temps[0..tempCount-1]) - min(...), soc clamped to 0..100
#include "unity.h"
#include <cstdint>
#include <cstring>
#include "src/model/bms_data.h"

void setUp(void) {
}

void tearDown(void) {
}

// TC-U-04: fixed cell[24] + cellCount; entries beyond cellCount are untouched.
void test_tc_u04_fixed_cell_array(void) {
    BmsData d;
    memset(&d, 0, sizeof(d));
    d.cellCount = 16;
    for (int i = 0; i < 16; i++) d.cell[i] = 3.0f + i * 0.01f;
    bms_data_compute_derived(&d);
    UNITY_TEST_ASSERT_EQUAL_UINT(16, d.cellCount);
    for (int i = 16; i < 24; i++) {
        UNITY_TEST_ASSERT_EQUAL_FLOAT(0.0f, d.cell[i]);
    }
    // voltageSpread = max - min over first cellCount entries = (3.0 + 15*0.01) - 3.0 = 0.15
    UNITY_TEST_ASSERT_EQUAL_FLOAT(0.15f, d.voltageSpread);
}

// TC-U-04: power = voltage * current (float; positive for charge, negative for discharge).
void test_tc_u04_power_is_voltage_times_current(void) {
    BmsData d;
    memset(&d, 0, sizeof(d));
    d.voltage = 12.0f;
    d.current = -2.0f;
    bms_data_compute_derived(&d);
    UNITY_TEST_ASSERT_EQUAL_FLOAT(-24.0f, d.power);

    d.voltage = 10.0f;
    d.current = 1.5f;
    bms_data_compute_derived(&d);
    UNITY_TEST_ASSERT_EQUAL_FLOAT(15.0f, d.power);
}

// TC-U-04: soc is clamped/validated to 0..100.
void test_tc_u04_soc_clamped_to_0_100(void) {
    BmsData d;
    memset(&d, 0, sizeof(d));
    d.soc = 150.0f;
    bms_data_compute_derived(&d);
    UNITY_TEST_ASSERT_EQUAL_FLOAT(100.0f, d.soc);

    d.soc = -5.0f;
    bms_data_compute_derived(&d);
    UNITY_TEST_ASSERT_EQUAL_FLOAT(0.0f, d.soc);
}

// TC-U-04: cell temperature spread = max - min over the first tempCount entries.
void test_tc_u04_temp_spread(void) {
    BmsData d;
    memset(&d, 0, sizeof(d));
    d.tempCount = 4;
    d.temps[0] = 38.5f;
    d.temps[1] = 39.0f;
    d.temps[2] = 40.2f;
    d.temps[3] = 37.8f;
    bms_data_compute_derived(&d);
    UNITY_TEST_ASSERT_EQUAL_UINT(4, d.tempCount);
    // max(38.5,39.0,40.2,37.8) - min = 40.2 - 37.8 = 2.4
    UNITY_TEST_ASSERT_EQUAL_FLOAT(2.4f, d.tempSpread);
}

// TC-U-05: 16S / 20S / 24S actual count fill; cellCount equals the real count.
void test_tc_u05_cell_count_16_20_24(void) {
    const int counts[3] = {16, 20, 24};
    for (int c = 0; c < 3; c++) {
        BmsData d;
        memset(&d, 0, sizeof(d));
        d.cellCount = (uint8_t)counts[c];
        for (int i = 0; i < counts[c]; i++) d.cell[i] = 3.0f + i * 0.1f;
        // entries beyond cellCount are sentinel and must not participate in computations
        if (counts[c] < 24) {
            for (int i = counts[c]; i < 24; i++) d.cell[i] = 999.0f;
        }
        bms_data_compute_derived(&d);
        UNITY_TEST_ASSERT_EQUAL_UINT((uint8_t)counts[c], d.cellCount);
        if (counts[c] < 24) {
            float mn = d.cell[0], mx = d.cell[0];
            for (int i = 1; i < counts[c]; i++) {
                if (d.cell[i] < mn) mn = d.cell[i];
                if (d.cell[i] > mx) mx = d.cell[i];
            }
            UNITY_TEST_ASSERT_EQUAL_FLOAT(mx - mn, d.voltageSpread);
        }
    }
}

// MOS charge/discharge states and alert bits are preserved.
void test_tc_u04_mos_states_and_alerts(void) {
    BmsData d;
    memset(&d, 0, sizeof(d));
    d.mosCharge = true;
    d.mosDischarge = false;
    d.alerts = 0x05u; // e.g. over/under voltage + over current
    bms_data_compute_derived(&d);
    UNITY_TEST_ASSERT_TRUE(d.mosCharge);
    UNITY_TEST_ASSERT_FALSE(d.mosDischarge);
    UNITY_TEST_ASSERT_EQUAL_UINT(0x05u, d.alerts);
}

// Timestamps: unix ms timestamp is carried through.
void test_tc_u04_timestamp(void) {
    BmsData d;
    memset(&d, 0, sizeof(d));
    d.ts = 1735305600000LL;
    bms_data_compute_derived(&d);
    UNITY_TEST_ASSERT_EQUAL_INT64(1735305600000LL, d.ts);
}

int main() {
    setUp();
    test_tc_u04_fixed_cell_array();
    test_tc_u04_power_is_voltage_times_current();
    test_tc_u04_soc_clamped_to_0_100();
    test_tc_u04_temp_spread();
    test_tc_u05_cell_count_16_20_24();
    test_tc_u04_mos_states_and_alerts();
    test_tc_u04_timestamp();
    tearDown();
    UnityHarness::report_summary();
    return UnityHarness::fail_count() == 0 ? 0 : 1;
}
