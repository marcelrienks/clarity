#include <unity.h>

#include "clarity/core/boot_guard.h"

using clarity::core::BootGuard;
using clarity::core::ResetClass;

void setUp()
{
}
void tearDown()
{
}

static BootGuard Fresh()
{
    BootGuard g{};
    g.OnBoot(ResetClass::PowerOn);
    return g;
}

void test_power_on_clears_everything_even_with_a_valid_state()
{
    BootGuard g = Fresh();
    g.failed_starts = 2;
    g.unexpected = 5;
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::PowerOn));
    TEST_ASSERT_EQUAL_UINT32(0, g.failed_starts);
    TEST_ASSERT_EQUAL_UINT32(0, g.unexpected);
}

void test_garbage_state_is_reset()
{
    BootGuard g{};
    g.magic = 0x12345678;
    g.failed_starts = 99;
    g.unexpected = 7;
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::Other));
    TEST_ASSERT_EQUAL_UINT32(BootGuard::MAGIC, g.magic);
    TEST_ASSERT_EQUAL_UINT32(0, g.failed_starts);
    TEST_ASSERT_EQUAL_UINT32(0, g.unexpected);
}

void test_unexpected_reset_with_invalid_state_is_not_a_failed_start()
{
    BootGuard g{};
    g.magic = 0;
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::Unexpected));
    TEST_ASSERT_EQUAL_UINT32(0, g.failed_starts);
}

void test_crash_before_stable_counts_as_failed_start()
{
    BootGuard g = Fresh();
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::Unexpected));
    TEST_ASSERT_EQUAL_UINT32(1, g.failed_starts);
    TEST_ASSERT_EQUAL_UINT32(1, g.unexpected);
}

void test_crash_loop_reaches_the_limit_on_the_third_crash()
{
    BootGuard g = Fresh();
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::Unexpected));
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::Unexpected));
    TEST_ASSERT_TRUE(g.OnBoot(ResetClass::Unexpected));
    TEST_ASSERT_EQUAL_UINT32(3, g.failed_starts);
}

void test_crash_after_a_stable_run_is_not_a_failed_start()
{
    BootGuard g = Fresh();
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::Unexpected));
    TEST_ASSERT_TRUE(g.OnTick(BootGuard::STABLE_UPTIME_MS));
    TEST_ASSERT_EQUAL_UINT32(0, g.failed_starts);
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::Unexpected)); // crash after 30 s of good running
    TEST_ASSERT_EQUAL_UINT32(0, g.failed_starts);
    TEST_ASSERT_EQUAL_UINT32(2, g.unexpected); // still counted for the warning
}

void test_stable_run_resets_earlier_failures()
{
    BootGuard g = Fresh();
    g.OnBoot(ResetClass::Unexpected);
    g.OnBoot(ResetClass::Unexpected);
    TEST_ASSERT_EQUAL_UINT32(2, g.failed_starts);
    TEST_ASSERT_FALSE(g.OnTick(BootGuard::STABLE_UPTIME_MS - 1));
    TEST_ASSERT_EQUAL_UINT32(2, g.failed_starts);
    TEST_ASSERT_TRUE(g.OnTick(BootGuard::STABLE_UPTIME_MS));
    TEST_ASSERT_EQUAL_UINT32(0, g.failed_starts);
    TEST_ASSERT_FALSE(g.OnTick(BootGuard::STABLE_UPTIME_MS + 1000)); // only once per run
}

void test_other_resets_keep_the_count_and_do_not_add_to_it()
{
    BootGuard g = Fresh();
    g.OnBoot(ResetClass::Unexpected);
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::Other));
    TEST_ASSERT_EQUAL_UINT32(1, g.failed_starts);
}

void test_init_failure_restarts_twice_then_stays()
{
    BootGuard g = Fresh();
    TEST_ASSERT_TRUE(g.OnInitFailure());
    g.OnBoot(ResetClass::Other);
    TEST_ASSERT_TRUE(g.OnInitFailure());
    g.OnBoot(ResetClass::Other);
    TEST_ASSERT_FALSE(g.OnInitFailure());
    TEST_ASSERT_EQUAL_UINT32(3, g.failed_starts);
    TEST_ASSERT_FALSE(g.OnInitFailure()); // does not run past the limit
    TEST_ASSERT_EQUAL_UINT32(3, g.failed_starts);
}

void test_crashes_and_init_failures_share_one_count()
{
    BootGuard g = Fresh();
    g.OnBoot(ResetClass::Unexpected);
    TEST_ASSERT_TRUE(g.OnInitFailure());
    g.OnBoot(ResetClass::Unexpected);
    TEST_ASSERT_TRUE(g.OnBoot(ResetClass::Unexpected));
}

void test_limit_state_survives_other_resets_until_power_cycle()
{
    BootGuard g = Fresh();
    g.OnBoot(ResetClass::Unexpected);
    g.OnBoot(ResetClass::Unexpected);
    TEST_ASSERT_TRUE(g.OnBoot(ResetClass::Unexpected));
    TEST_ASSERT_TRUE(g.OnBoot(ResetClass::Other)); // still at the limit
    TEST_ASSERT_FALSE(g.OnBoot(ResetClass::PowerOn));
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_power_on_clears_everything_even_with_a_valid_state);
    RUN_TEST(test_garbage_state_is_reset);
    RUN_TEST(test_unexpected_reset_with_invalid_state_is_not_a_failed_start);
    RUN_TEST(test_crash_before_stable_counts_as_failed_start);
    RUN_TEST(test_crash_loop_reaches_the_limit_on_the_third_crash);
    RUN_TEST(test_crash_after_a_stable_run_is_not_a_failed_start);
    RUN_TEST(test_stable_run_resets_earlier_failures);
    RUN_TEST(test_other_resets_keep_the_count_and_do_not_add_to_it);
    RUN_TEST(test_init_failure_restarts_twice_then_stays);
    RUN_TEST(test_crashes_and_init_failures_share_one_count);
    RUN_TEST(test_limit_state_survives_other_resets_until_power_cycle);
    return UNITY_END();
}
