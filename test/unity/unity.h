// Minimal Unity-compatible test harness (scaffolding only).
// Purpose: let the red-phase Unity tests (test/test_ble_parser, test/test_bms_data)
// compile standalone with g++/clang++ using -I test/unity.
// Once task 05 scaffolds platformio.ini ([env:native], framework = unity),
// the real Unity framework is used instead; this shim is only for red-phase runs.
#ifndef UNITY_H
#define UNITY_H

#include <cstdio>
#include <cmath>

namespace UnityHarness {
inline int& fail_count() {
    static int c = 0;
    return c;
}
inline int& pass_count() {
    static int c = 0;
    return c;
}
inline void report_summary() {
    printf("Unity harness: %d passed, %d failed\n", pass_count(), fail_count());
}
}

#define UNITY_TEST_ASSERT_EQUAL_INT(exp, act) \
    do { if ((exp) != (act)) { \
        printf("FAIL %s:%d: expected %lld, got %lld\n", __FILE__, __LINE__, \
               (long long)(exp), (long long)(act)); \
        UnityHarness::fail_count()++; \
    } } while (0)

#define UNITY_TEST_ASSERT_EQUAL_UINT(exp, act) \
    do { unsigned long long e_ = (unsigned long long)(exp); \
         unsigned long long a_ = (unsigned long long)(act); \
         if (e_ != a_) { \
        printf("FAIL %s:%d: expected %llu, got %llu\n", __FILE__, __LINE__, \
               e_, a_); \
        UnityHarness::fail_count()++; \
    } } while (0)

#define UNITY_TEST_ASSERT_EQUAL_FLOAT(exp, act) \
    do { double e_ = (exp); double a_ = (act); \
         double diff = e_ - a_; if (diff < 0) diff = -diff; \
         if (diff > 1e-4 * (e_ > 1.0 ? e_ : 1.0)) { \
        printf("FAIL %s:%d: expected %g, got %g\n", __FILE__, __LINE__, e_, a_); \
        UnityHarness::fail_count()++; \
    } } while (0)

#define UNITY_TEST_ASSERT_EQUAL_INT64(exp, act) \
    do { long long e_ = (long long)(exp); long long a_ = (long long)(act); \
         if (e_ != a_) { \
        printf("FAIL %s:%d: expected %lld, got %lld\n", __FILE__, __LINE__, e_, a_); \
        UnityHarness::fail_count()++; \
    } } while (0)

#define UNITY_TEST_ASSERT_TRUE(cond) \
    do { if (!(cond)) { \
        printf("FAIL %s:%d: expected true: %s\n", __FILE__, __LINE__, #cond); \
        UnityHarness::fail_count()++; \
    } } while (0)

#define UNITY_TEST_ASSERT_FALSE(cond) \
    do { if ((cond)) { \
        printf("FAIL %s:%d: expected false: %s\n", __FILE__, __LINE__, #cond); \
        UnityHarness::fail_count()++; \
    } } while (0)

#define UNITY_TEST_ASSERT_NOTNULL(p) \
    do { if ((p) == nullptr) { \
        printf("FAIL %s:%d: expected non-null\n", __FILE__, __LINE__); \
        UnityHarness::fail_count()++; \
    } } while (0)

#endif // UNITY_H
