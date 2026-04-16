#include <unity.h>

// ─── Helpers under test ───────────────────────────────────────────────────────
// These are host-side utility functions. As the repo grows, add testable
// helpers here (e.g. config generators, pin lookup tables, board validators).

// Example: a simple lookup that maps a board define string to a human name.
// In real usage this would live in a shared header; kept inline here to show
// the testing pattern without pulling in Arduino headers.
static const char* boardDisplayName(const char* define) {
    if (!define) return "unknown";
    if (__builtin_strcmp(define, "CAMERA_MODEL_TTGO_T_CAMERA_PLUS") == 0)
        return "TTGO T-Camera Plus";
    if (__builtin_strcmp(define, "ALIEXPRESS_ESP32C3") == 0)
        return "DFRobot Beetle ESP32-C3";
    if (__builtin_strcmp(define, "TENERGY_ESP32S3") == 0)
        return "TTGO T-Energy ESP32-S3";
    if (__builtin_strcmp(define, "SEEED_XIAO_ESP32S3") == 0)
        return "Seeed XIAO ESP32-S3";
    if (__builtin_strcmp(define, "SEEED_XIAO_ESP32C3") == 0)
        return "Seeed XIAO ESP32-C3";
    if (__builtin_strcmp(define, "ESP32DEV_EPAPER_2IN13") == 0)
        return "ESP32 Dev + 2.13in Epaper";
    if (__builtin_strcmp(define, "LILYGO_T5_EPAPER_2IN13_GRAY") == 0)
        return "LilyGo T5 + 2.13in 4-gray Epaper";
    return "unknown";
}

// ─── Tests ────────────────────────────────────────────────────────────────────

void test_known_board_names(void) {
    TEST_ASSERT_EQUAL_STRING("TTGO T-Camera Plus",
        boardDisplayName("CAMERA_MODEL_TTGO_T_CAMERA_PLUS"));
    TEST_ASSERT_EQUAL_STRING("DFRobot Beetle ESP32-C3",
        boardDisplayName("ALIEXPRESS_ESP32C3"));
    TEST_ASSERT_EQUAL_STRING("TTGO T-Energy ESP32-S3",
        boardDisplayName("TENERGY_ESP32S3"));
    TEST_ASSERT_EQUAL_STRING("Seeed XIAO ESP32-S3",
        boardDisplayName("SEEED_XIAO_ESP32S3"));
    TEST_ASSERT_EQUAL_STRING("Seeed XIAO ESP32-C3",
        boardDisplayName("SEEED_XIAO_ESP32C3"));
    TEST_ASSERT_EQUAL_STRING("ESP32 Dev + 2.13in Epaper",
        boardDisplayName("ESP32DEV_EPAPER_2IN13"));
    TEST_ASSERT_EQUAL_STRING("LilyGo T5 + 2.13in 4-gray Epaper",
        boardDisplayName("LILYGO_T5_EPAPER_2IN13_GRAY"));
}

void test_unknown_board_returns_unknown(void) {
    TEST_ASSERT_EQUAL_STRING("unknown", boardDisplayName("NOT_A_BOARD"));
    TEST_ASSERT_EQUAL_STRING("unknown", boardDisplayName(nullptr));
}

// ─── Entry point ──────────────────────────────────────────────────────────────

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_known_board_names);
    RUN_TEST(test_unknown_board_returns_unknown);
    return UNITY_END();
}
