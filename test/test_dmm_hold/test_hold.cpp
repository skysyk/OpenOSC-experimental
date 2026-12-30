#include "openosc/measurement/dmm/hold.hpp"
#include <unity.h>

using namespace openosc;
using namespace openosc::dmm;

void setUp() {}
void tearDown() {}

namespace {
Result volts(unsigned ms, double value = 1.0) {
    Result r;
    r.kind = Kind::Dc;
    r.primary = {value, Quantity::Voltage, DataStatus::Ok};
    r.decimals = 4;
    r.unit[0] = 'V';
    r.timestampUs = ms * 1000ULL;
    r.sequence = ms;
    return r;
}
void expect(const HoldDetector &detector, unsigned ms, unsigned remaining, bool autoHeld = false) {
    const auto progress = detector.progress(ms * 1000ULL);
    TEST_ASSERT_EQUAL_UINT(remaining, progress.remainingPercent);
    TEST_ASSERT_EQUAL(autoHeld, progress.autoHeld);
}
} // namespace

void test_delay_counts_without_packets_then_waits_for_a_valid_reading() {
    HoldDetector d;
    TEST_ASSERT_FALSE(d.arm(0)); // Manual
    expect(d, 10, 0);
    d.configure({HoldMode::Delayed, 2000});
    TEST_ASSERT_TRUE(d.arm(100000));
    expect(d, 100, 100);
    expect(d, 1100, 50);
    expect(d, 2099, 1);
    auto invalid = volts(2100);
    invalid.primary.status = DataStatus::Overload;
    d.observe(invalid, {});
    expect(d, 2100, 100);
    TEST_ASSERT_NULL(d.captured());
    d.observe(volts(2200), {});
    TEST_ASSERT_NOT_NULL(d.captured());
    expect(d, 2200, 0);
}

void test_stable_uses_the_slower_of_sample_count_and_time() {
    HoldDetector d;
    HoldSettings settings{HoldMode::Stable};
    settings.minReadings = 5;
    d.configure(settings);
    TEST_ASSERT_TRUE(d.arm(0));
    d.observe(volts(100), {});
    expect(d, 100, 100);
    d.observe(volts(200), {});
    expect(d, 200, 90);
    expect(d, 1100, 90); // No progress just from waiting.
    d.observe(volts(1100), {});
    expect(d, 1100, 50);
    d.observe(volts(1200), {});
    expect(d, 1200, 25);
    d.observe(volts(1300), {});
    TEST_ASSERT_NOT_NULL(d.captured());
    expect(d, 1300, 0);
}

void test_stable_restarts_on_jumps_drift_range_changes_and_gaps() {
    HoldDetector d;
    d.configure({HoldMode::Stable});
    TEST_ASSERT_TRUE(d.arm(0));
    d.observe(volts(100), {});
    d.observe(volts(600), {});
    expect(d, 600, 50);
    d.observe(volts(700, 2.0), {});
    expect(d, 700, 100);
    d.observe(volts(1200, 2.0002), {});
    expect(d, 1200, 50);
    d.observe(volts(1700, 2.0004), {}); // Four digits of drift in a five-digit band.
    TEST_ASSERT_NULL(d.captured());
    expect(d, 1700, 100);
    auto change = volts(1800, 2.0);
    change.decimals = 3;
    d.observe(change, {});
    expect(d, 1800, 100);
    d.observe(volts(1900), {});
    d.observe(volts(2400), {});
    expect(d, 2400, 50);
    d.service(4400001);
    expect(d, 4401, 100);
}

void test_auto_keeps_the_previous_snapshot_while_counting_again() {
    HoldDetector d;
    d.configure({HoldMode::Auto});
    TEST_ASSERT_TRUE(d.arm(0));
    d.observe(volts(100), {});
    d.observe(volts(600), {});
    expect(d, 600, 50);
    d.observe(volts(1100), {});
    expect(d, 1100, 0, true);
    d.observe(volts(1200, 1.001), {}); // Inside the rearm threshold.
    expect(d, 1200, 0, true);
    d.observe(volts(1300, 0), {}); // Inside the deadband.
    expect(d, 1300, 100);
    d.observe(volts(1400, 2), {});
    d.observe(volts(1900, 2), {});
    expect(d, 1900, 50);
    TEST_ASSERT_NOT_NULL(d.captured());
    TEST_ASSERT_EQUAL_UINT(1100, d.captured()->sequence);
    d.observe(volts(2400, 2), {});
    expect(d, 2400, 0, true);
    TEST_ASSERT_EQUAL_UINT(2400, d.captured()->sequence);
    d.observe(volts(2500, 1), {});
    expect(d, 2500, 100);
    d.cancel();
    expect(d, 2500, 0);
    TEST_ASSERT_NULL(d.captured());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_delay_counts_without_packets_then_waits_for_a_valid_reading);
    RUN_TEST(test_stable_uses_the_slower_of_sample_count_and_time);
    RUN_TEST(test_stable_restarts_on_jumps_drift_range_changes_and_gaps);
    RUN_TEST(test_auto_keeps_the_previous_snapshot_while_counting_again);
    return UNITY_END();
}
