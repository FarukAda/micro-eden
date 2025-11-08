#include <unity.h>
#include <stdint.h>

// Basic math and logic tests that don't require Arduino
void test_basic_math(void) {
    TEST_ASSERT_EQUAL(4, 2 + 2);
    TEST_ASSERT_EQUAL(10, 5 * 2);
}

void test_comparison(void) {
    TEST_ASSERT_TRUE(10 > 5);
    TEST_ASSERT_FALSE(3 > 10);
}

void test_array_operations(void) {
    int arr[] = {1, 2, 3, 4, 5};
    TEST_ASSERT_EQUAL(5, sizeof(arr) / sizeof(arr[0]));
    TEST_ASSERT_EQUAL(3, arr[2]);
}

// Test Unity framework is working
void test_unity_framework(void) {
    TEST_ASSERT_EQUAL_STRING("hello", "hello");
    TEST_ASSERT_NOT_EQUAL(100, 200);
}

// ============================================================================
// Schedule Logic Tests
// These test the business logic patterns used in ScheduleController
// ============================================================================

// Test the progress update logic that was fixed for underflow
// This mirrors the algorithm in ScheduleController::updateProgress
struct MockSchedule {
    uint8_t progress;
    uint8_t totalProgress;
    uint8_t stage;
    uint8_t stageDurations[5];
};

void updateProgress(MockSchedule &schedule, uint8_t new_progress) {
    uint8_t old = schedule.progress;
    schedule.progress = new_progress;

    // Prevent underflow when new_progress < old
    if (new_progress >= old) {
        schedule.totalProgress += (new_progress - old);
    } else {
        // If progress is being set backwards, recalculate totalProgress
        schedule.totalProgress = new_progress;
        for (uint8_t i = 0; i < schedule.stage; ++i) {
            schedule.totalProgress += schedule.stageDurations[i];
        }
    }
}

// Test forward progress updates
void test_progress_forward(void) {
    MockSchedule s = {0};
    s.progress = 5;
    s.totalProgress = 10;
    s.stage = 1;
    s.stageDurations[0] = 3;

    updateProgress(s, 8);

    TEST_ASSERT_EQUAL(8, s.progress);
    TEST_ASSERT_EQUAL(13, s.totalProgress); // 10 + (8 - 5)
}

// Test backward progress updates (underflow prevention)
void test_progress_backward(void) {
    MockSchedule s = {0};
    s.progress = 5;
    s.totalProgress = 20;
    s.stage = 2;
    s.stageDurations[0] = 7;
    s.stageDurations[1] = 10;

    updateProgress(s, 2);

    TEST_ASSERT_EQUAL(2, s.progress);
    // Should recalculate: 2 + 7 + 10 = 19
    TEST_ASSERT_EQUAL(19, s.totalProgress);
}

// Test progress at stage 0
void test_progress_stage_zero(void) {
    MockSchedule s = {0};
    s.progress = 3;
    s.totalProgress = 3;
    s.stage = 0;

    updateProgress(s, 2);

    TEST_ASSERT_EQUAL(2, s.progress);
    TEST_ASSERT_EQUAL(2, s.totalProgress);
}

// Test stage completion logic
bool isStageCompleted(uint8_t progress, uint8_t duration) {
    return progress >= duration;
}

void test_stage_completion(void) {
    TEST_ASSERT_TRUE(isStageCompleted(10, 10));
    TEST_ASSERT_TRUE(isStageCompleted(11, 10));
    TEST_ASSERT_FALSE(isStageCompleted(9, 10));
    TEST_ASSERT_FALSE(isStageCompleted(0, 10));
}

// Test schedule completion logic
bool isScheduleCompleted(uint8_t totalProgress, uint8_t totalDuration) {
    return totalProgress >= totalDuration;
}

void test_schedule_completion(void) {
    TEST_ASSERT_TRUE(isScheduleCompleted(100, 100));
    TEST_ASSERT_TRUE(isScheduleCompleted(101, 100));
    TEST_ASSERT_FALSE(isScheduleCompleted(99, 100));
    TEST_ASSERT_FALSE(isScheduleCompleted(0, 100));
}

// Test total duration calculation
uint8_t calculateTotalDuration(const uint8_t durations[], uint8_t count) {
    uint8_t total = 0;
    for (uint8_t i = 0; i < count; ++i) {
        total += durations[i];
    }
    return total;
}

void test_total_duration_calculation(void) {
    uint8_t durations1[] = {3, 21, 50, 10, 67};
    TEST_ASSERT_EQUAL(151, calculateTotalDuration(durations1, 5));

    uint8_t durations2[] = {0, 0, 0, 0, 0};
    TEST_ASSERT_EQUAL(0, calculateTotalDuration(durations2, 5));

    uint8_t durations3[] = {255, 0, 0, 0, 0};
    TEST_ASSERT_EQUAL(255, calculateTotalDuration(durations3, 5));
}

// Test light time calculation logic
bool isLightTime(uint8_t currentHour, uint8_t lightHours) {
    return currentHour < lightHours;
}

void test_light_time(void) {
    // 18 hours of light (0-17 is light, 18-23 is dark)
    TEST_ASSERT_TRUE(isLightTime(0, 18));
    TEST_ASSERT_TRUE(isLightTime(10, 18));
    TEST_ASSERT_TRUE(isLightTime(17, 18));
    TEST_ASSERT_FALSE(isLightTime(18, 18));
    TEST_ASSERT_FALSE(isLightTime(23, 18));
}

// Test same day comparison logic
struct MockTime {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hours;
};

bool isSameDay(const MockTime &a, const MockTime &b) {
    return a.year == b.year && a.month == b.month && a.day == b.day;
}

void test_same_day_comparison(void) {
    MockTime t1 = {2025, 1, 15, 10};
    MockTime t2 = {2025, 1, 15, 20};
    MockTime t3 = {2025, 1, 16, 10};
    MockTime t4 = {2024, 1, 15, 10};

    TEST_ASSERT_TRUE(isSameDay(t1, t2));   // Same day, different hours
    TEST_ASSERT_FALSE(isSameDay(t1, t3));  // Different day
    TEST_ASSERT_FALSE(isSameDay(t1, t4));  // Different year
}

// Test stage duration bounds checking
uint8_t boundedDurationOption(uint8_t option, uint8_t maxOptions) {
    if (option >= maxOptions) {
        return maxOptions - 1;
    }
    return option;
}

void test_duration_option_bounds(void) {
    TEST_ASSERT_EQUAL(0, boundedDurationOption(0, 4));
    TEST_ASSERT_EQUAL(2, boundedDurationOption(2, 4));
    TEST_ASSERT_EQUAL(3, boundedDurationOption(3, 4));
    TEST_ASSERT_EQUAL(3, boundedDurationOption(4, 4));  // Out of bounds
    TEST_ASSERT_EQUAL(3, boundedDurationOption(10, 4)); // Way out of bounds
}

// Test overflow scenarios
void test_progress_overflow_prevention(void) {
    MockSchedule s = {0};
    s.progress = 250;
    s.totalProgress = 250;
    s.stage = 0;

    updateProgress(s, 255);

    TEST_ASSERT_EQUAL(255, s.progress);
    TEST_ASSERT_EQUAL(255, s.totalProgress);
}

void test_total_duration_overflow(void) {
    // Test that we handle large durations correctly
    uint8_t durations[] = {100, 100, 50, 0, 5};
    uint8_t total = calculateTotalDuration(durations, 5);
    TEST_ASSERT_EQUAL(255, total); // Would be 255 (uint8_t max)
}

int main(int argc, char **argv) {
    UNITY_BEGIN();

    // Framework sanity tests
    RUN_TEST(test_basic_math);
    RUN_TEST(test_comparison);
    RUN_TEST(test_array_operations);
    RUN_TEST(test_unity_framework);

    // Progress update tests
    RUN_TEST(test_progress_forward);
    RUN_TEST(test_progress_backward);
    RUN_TEST(test_progress_stage_zero);
    RUN_TEST(test_progress_overflow_prevention);

    // Completion tests
    RUN_TEST(test_stage_completion);
    RUN_TEST(test_schedule_completion);

    // Calculation tests
    RUN_TEST(test_total_duration_calculation);
    RUN_TEST(test_total_duration_overflow);

    // Time-based tests
    RUN_TEST(test_light_time);
    RUN_TEST(test_same_day_comparison);

    // Bounds checking tests
    RUN_TEST(test_duration_option_bounds);

    return UNITY_END();
}
