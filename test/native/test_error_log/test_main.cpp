#include <cstdint>
#include <cstring>

#include <unity.h>

#include "clarity/core/error_log.h"

using namespace clarity::core;

void setUp()
{
}
void tearDown()
{
}

namespace
{
void fill(ErrorLog &log, ErrorLevel level, uint32_t first_ms, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        log.Report(first_ms + static_cast<uint32_t>(i), level, Fault::DebugTest, "fill", "e%u",
                   static_cast<unsigned>(i));
    }
}
} // namespace

void test_new_log_is_empty()
{
    ErrorLog log;
    TEST_ASSERT_FALSE(log.HasActive());
    TEST_ASSERT_EQUAL_UINT(0, log.Count());
    TEST_ASSERT_EQUAL_UINT32(0, log.Revision());
}

void test_report_stores_all_fields()
{
    ErrorLog log;
    TEST_ASSERT_TRUE(
        log.Report(1234, ErrorLevel::Error, Fault::NvsWriteFailed, "Storage", "key %s failed (%d)", "abc", 7));
    TEST_ASSERT_TRUE(log.HasActive());
    TEST_ASSERT_EQUAL_UINT(1, log.Count());
    const ErrorInfo &e = log.At(0);
    TEST_ASSERT_EQUAL(ErrorLevel::Error, e.level);
    TEST_ASSERT_EQUAL(Fault::NvsWriteFailed, e.fault);
    TEST_ASSERT_EQUAL_STRING("Storage", e.source);
    TEST_ASSERT_EQUAL_STRING("key abc failed (7)", e.message);
    TEST_ASSERT_EQUAL_UINT32(1234, e.timestamp);
    TEST_ASSERT_NOT_EQUAL_UINT32(0, e.serial);
    TEST_ASSERT_FALSE(e.shown);
}

void test_report_without_format_has_empty_message()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Warning, Fault::DebugTest, "src");
    TEST_ASSERT_EQUAL_STRING("", log.At(0).message);
}

void test_long_message_is_truncated_and_terminated()
{
    ErrorLog log;
    char big[400];
    std::memset(big, 'x', sizeof(big) - 1);
    big[sizeof(big) - 1] = '\0';
    log.Report(0, ErrorLevel::Error, Fault::DebugTest, "src", "%s", big);
    TEST_ASSERT_EQUAL_UINT(ErrorInfo::MESSAGE_SIZE - 1, std::strlen(log.At(0).message));
}

void test_entries_keep_report_order()
{
    ErrorLog log;
    log.Report(1, ErrorLevel::Warning, Fault::DebugTest, "a");
    log.Report(2, ErrorLevel::Critical, Fault::DebugTest, "b");
    log.Report(3, ErrorLevel::Error, Fault::DebugTest, "c");
    TEST_ASSERT_EQUAL_STRING("a", log.At(0).source);
    TEST_ASSERT_EQUAL_STRING("b", log.At(1).source);
    TEST_ASSERT_EQUAL_STRING("c", log.At(2).source);
}

void test_revision_bumps_on_every_report()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Error, Fault::DebugTest, "a");
    TEST_ASSERT_EQUAL_UINT32(1, log.Revision());
    log.Report(1, ErrorLevel::Error, Fault::DebugTest, "b");
    TEST_ASSERT_EQUAL_UINT32(2, log.Revision());
}

void test_holds_ten_without_loss()
{
    ErrorLog log;
    fill(log, ErrorLevel::Error, 0, 10);
    TEST_ASSERT_EQUAL_UINT(10, log.Count());
    TEST_ASSERT_EQUAL_STRING("e0", log.At(0).message);
    TEST_ASSERT_EQUAL_STRING("e9", log.At(9).message);
}

void test_full_same_level_drops_oldest()
{
    ErrorLog log;
    fill(log, ErrorLevel::Error, 100, 10);
    TEST_ASSERT_TRUE(log.Report(200, ErrorLevel::Error, Fault::DebugTest, "new", "new"));
    TEST_ASSERT_EQUAL_UINT(10, log.Count());
    TEST_ASSERT_EQUAL_STRING("e1", log.At(0).message);
    TEST_ASSERT_EQUAL_STRING("new", log.At(9).message);
}

void test_full_of_errors_rejects_new_warning()
{
    ErrorLog log;
    fill(log, ErrorLevel::Error, 100, 10);
    const uint32_t rev = log.Revision();
    TEST_ASSERT_FALSE(log.Report(200, ErrorLevel::Warning, Fault::DebugTest, "w", "w"));
    TEST_ASSERT_EQUAL_UINT(10, log.Count());
    TEST_ASSERT_EQUAL_STRING("e0", log.At(0).message);
    TEST_ASSERT_EQUAL_UINT32(rev, log.Revision());
}

void test_full_of_warnings_accepts_critical_and_drops_oldest_warning()
{
    ErrorLog log;
    fill(log, ErrorLevel::Warning, 100, 10);
    TEST_ASSERT_TRUE(log.Report(110, ErrorLevel::Critical, Fault::DebugTest, "c", "c"));
    TEST_ASSERT_EQUAL_UINT(10, log.Count());
    TEST_ASSERT_EQUAL_STRING("e1", log.At(0).message);
    TEST_ASSERT_EQUAL_STRING("c", log.At(9).message);
}

void test_trim_drops_lowest_severity_before_older_higher_severity()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Critical, Fault::DebugTest, "crit0", "crit0"); // oldest of all
    fill(log, ErrorLevel::Error, 10, 8);
    log.Report(50, ErrorLevel::Warning, Fault::DebugTest, "warn", "warn"); // newest, lowest severity
    TEST_ASSERT_EQUAL_UINT(10, log.Count());
    log.Report(60, ErrorLevel::Error, Fault::DebugTest, "err-new", "err-new");
    TEST_ASSERT_EQUAL_UINT(10, log.Count());
    bool has_crit = false;
    bool has_warn = false;
    for (size_t i = 0; i < log.Count(); ++i)
    {
        has_crit |= std::strcmp(log.At(i).source, "crit0") == 0;
        has_warn |= std::strcmp(log.At(i).source, "warn") == 0;
    }
    TEST_ASSERT_TRUE(has_crit);
    TEST_ASSERT_FALSE(has_warn);
}

void test_trim_among_mixed_keeps_highest_then_newest()
{
    ErrorLog log;
    fill(log, ErrorLevel::Critical, 0, 3);
    fill(log, ErrorLevel::Error, 10, 3);
    fill(log, ErrorLevel::Warning, 20, 4);
    log.Report(30, ErrorLevel::Error, Fault::DebugTest, "x", "x");
    // The oldest warning (timestamp 20) goes
    TEST_ASSERT_EQUAL_UINT(10, log.Count());
    uint32_t warnings = 0;
    for (size_t i = 0; i < log.Count(); ++i)
    {
        if (log.At(i).level == ErrorLevel::Warning)
        {
            ++warnings;
            TEST_ASSERT_TRUE(log.At(i).timestamp != 20);
        }
    }
    TEST_ASSERT_EQUAL_UINT32(3, warnings);
}

namespace
{
/// Reports one entry and marks it shown at `now`; returns its serial
uint32_t ReportShown(ErrorLog &log, uint32_t now, ErrorLevel level, const char *source)
{
    log.Report(now, level, Fault::DebugTest, source);
    const uint32_t serial = log.At(log.Count() - 1).serial;
    log.MarkShown(serial, now);
    return serial;
}
} // namespace

void test_an_unshown_entry_does_not_expire()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Warning, Fault::DebugTest, "w");
    log.Report(0, ErrorLevel::Error, Fault::DebugTest, "e");
    log.Expire(1000000);
    TEST_ASSERT_EQUAL_UINT(2, log.Count());
}

void test_a_shown_warning_expires_3s_after_it_first_showed()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Warning, Fault::DebugTest, "w"); // reported long before it shows
    log.MarkShown(log.At(0).serial, 10000);
    log.Expire(12999);
    TEST_ASSERT_EQUAL_UINT(1, log.Count());
    log.Expire(13000);
    TEST_ASSERT_EQUAL_UINT(0, log.Count());
}

void test_a_shown_error_expires_5s_after_it_first_showed()
{
    ErrorLog log;
    ReportShown(log, 2000, ErrorLevel::Error, "e");
    log.Expire(6999);
    TEST_ASSERT_EQUAL_UINT(1, log.Count());
    log.Expire(7000);
    TEST_ASSERT_EQUAL_UINT(0, log.Count());
}

void test_expiry_also_applies_while_the_entry_is_still_shown_and_marked_again()
{
    ErrorLog log;
    const uint32_t serial = ReportShown(log, 0, ErrorLevel::Warning, "w");
    log.MarkShown(serial, 2500); // showing again does not restart the clock
    log.Expire(3000);
    TEST_ASSERT_EQUAL_UINT(0, log.Count());
}

void test_a_clock_of_zero_still_counts_as_shown()
{
    ErrorLog log;
    ReportShown(log, 0, ErrorLevel::Warning, "w");
    log.Expire(3000);
    TEST_ASSERT_EQUAL_UINT(0, log.Count());
}

void test_a_critical_never_expires()
{
    ErrorLog log;
    ReportShown(log, 0, ErrorLevel::Critical, "c");
    log.Expire(UINT32_MAX / 2);
    TEST_ASSERT_EQUAL_UINT(1, log.Count());
}

void test_expiry_across_millis_wrap()
{
    ErrorLog log;
    ReportShown(log, UINT32_MAX - 1000, ErrorLevel::Warning, "w");
    log.Expire(1000); // 2001 ms later
    TEST_ASSERT_EQUAL_UINT(1, log.Count());
    log.Expire(2000); // 3001 ms later
    TEST_ASSERT_EQUAL_UINT(0, log.Count());
}

void test_expire_bumps_revision_only_when_something_expired_and_keeps_order()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Error, Fault::DebugTest, "a");
    ReportShown(log, 1, ErrorLevel::Warning, "w");
    log.Report(2, ErrorLevel::Error, Fault::DebugTest, "b");
    const uint32_t rev = log.Revision();
    log.Expire(2000);
    TEST_ASSERT_EQUAL_UINT32(rev, log.Revision());
    log.Expire(5000);
    TEST_ASSERT_EQUAL_UINT32(rev + 1, log.Revision());
    TEST_ASSERT_EQUAL_UINT(2, log.Count());
    TEST_ASSERT_EQUAL_STRING("a", log.At(0).source);
    TEST_ASSERT_EQUAL_STRING("b", log.At(1).source);
}

void test_mark_shown_does_not_bump_the_revision_and_ignores_unknown_serials()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Error, Fault::DebugTest, "a");
    const uint32_t rev = log.Revision();
    log.MarkShown(log.At(0).serial, 5);
    log.MarkShown(9999, 5);
    TEST_ASSERT_EQUAL_UINT32(rev, log.Revision());
    TEST_ASSERT_TRUE(log.At(0).shown);
    TEST_ASSERT_EQUAL_UINT32(5, log.At(0).shown_at);
}

void test_a_press_removes_a_critical_and_any_other_level()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Error, Fault::DebugTest, "a");
    log.Report(1, ErrorLevel::Critical, Fault::DebugTest, "c");
    log.Report(2, ErrorLevel::Warning, Fault::DebugTest, "w");
    const uint32_t rev = log.Revision();
    log.RemoveSerial(log.At(1).serial);
    TEST_ASSERT_EQUAL_UINT(2, log.Count());
    TEST_ASSERT_EQUAL_STRING("a", log.At(0).source);
    TEST_ASSERT_EQUAL_STRING("w", log.At(1).source);
    TEST_ASSERT_EQUAL_UINT32(rev + 1, log.Revision());
    log.RemoveSerial(log.At(0).serial);
    log.RemoveSerial(log.At(0).serial);
    TEST_ASSERT_FALSE(log.HasActive());
}

void test_remove_of_an_unknown_serial_is_a_no_op()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Error, Fault::DebugTest, "a");
    const uint32_t rev = log.Revision();
    log.RemoveSerial(0);
    log.RemoveSerial(99999);
    TEST_ASSERT_EQUAL_UINT(1, log.Count());
    TEST_ASSERT_EQUAL_UINT32(rev, log.Revision());
}

void test_serials_are_unique_and_never_zero()
{
    ErrorLog log;
    for (uint32_t round = 0; round < 3; ++round)
    {
        fill(log, ErrorLevel::Error, 0, 10); // overflows the log, so entries are dropped and replaced
    }
    for (size_t i = 0; i < log.Count(); ++i)
    {
        TEST_ASSERT_NOT_EQUAL_UINT32(0, log.At(i).serial);
        for (size_t j = i + 1; j < log.Count(); ++j)
        {
            TEST_ASSERT_NOT_EQUAL_UINT32(log.At(i).serial, log.At(j).serial);
        }
    }
}

void test_a_serial_is_not_reused_after_removal()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Error, Fault::DebugTest, "a");
    const uint32_t first = log.At(0).serial;
    log.RemoveSerial(first);
    log.Report(1, ErrorLevel::Error, Fault::DebugTest, "b");
    TEST_ASSERT_NOT_EQUAL_UINT32(first, log.At(0).serial);
}

void test_top_is_the_most_severe_then_the_oldest()
{
    ErrorLog log;
    TEST_ASSERT_EQUAL_UINT(0, log.Top()); // empty: Count()
    log.Report(0, ErrorLevel::Warning, Fault::DebugTest, "w");
    log.Report(1, ErrorLevel::Error, Fault::DebugTest, "e1");
    log.Report(2, ErrorLevel::Error, Fault::DebugTest, "e2");
    TEST_ASSERT_EQUAL_STRING("e1", log.At(log.Top()).source);
    log.Report(3, ErrorLevel::Critical, Fault::DebugTest, "c1");
    log.Report(4, ErrorLevel::Critical, Fault::DebugTest, "c2");
    TEST_ASSERT_EQUAL_STRING("c1", log.At(log.Top()).source);
    log.RemoveSerial(log.At(log.Top()).serial);
    TEST_ASSERT_EQUAL_STRING("c2", log.At(log.Top()).source);
}

void test_report_does_not_expire_anything()
{
    ErrorLog log;
    fill(log, ErrorLevel::Warning, 0, 3);
    for (size_t i = 0; i < 3; ++i)
    {
        log.MarkShown(log.At(i).serial, 0);
    }
    log.Report(20000, ErrorLevel::Warning, Fault::DebugTest, "new", "new");
    TEST_ASSERT_EQUAL_UINT(4, log.Count());
}

void test_clear_removes_everything_including_critical()
{
    ErrorLog log;
    log.Report(0, ErrorLevel::Critical, Fault::DebugTest, "c");
    log.Report(0, ErrorLevel::Error, Fault::DebugTest, "e");
    const uint32_t rev = log.Revision();
    log.Clear();
    TEST_ASSERT_FALSE(log.HasActive());
    TEST_ASSERT_EQUAL_UINT(0, log.Count());
    TEST_ASSERT_EQUAL_UINT32(rev + 1, log.Revision());
}

void test_clear_on_empty_log_does_not_bump_revision()
{
    ErrorLog log;
    log.Clear();
    TEST_ASSERT_EQUAL_UINT32(0, log.Revision());
}

void test_at_out_of_range_returns_an_empty_entry()
{
    ErrorLog log;
    const ErrorInfo &e = log.At(3);
    TEST_ASSERT_EQUAL_STRING("", e.message);
    TEST_ASSERT_EQUAL_UINT32(0, e.serial);
}

void test_log_is_usable_again_after_clear()
{
    ErrorLog log;
    fill(log, ErrorLevel::Error, 0, 10);
    log.Clear();
    fill(log, ErrorLevel::Warning, 0, 3);
    TEST_ASSERT_EQUAL_UINT(3, log.Count());
    TEST_ASSERT_EQUAL_STRING("e0", log.At(0).message);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_new_log_is_empty);
    RUN_TEST(test_report_stores_all_fields);
    RUN_TEST(test_report_without_format_has_empty_message);
    RUN_TEST(test_long_message_is_truncated_and_terminated);
    RUN_TEST(test_entries_keep_report_order);
    RUN_TEST(test_revision_bumps_on_every_report);
    RUN_TEST(test_holds_ten_without_loss);
    RUN_TEST(test_full_same_level_drops_oldest);
    RUN_TEST(test_full_of_errors_rejects_new_warning);
    RUN_TEST(test_full_of_warnings_accepts_critical_and_drops_oldest_warning);
    RUN_TEST(test_trim_drops_lowest_severity_before_older_higher_severity);
    RUN_TEST(test_trim_among_mixed_keeps_highest_then_newest);
    RUN_TEST(test_an_unshown_entry_does_not_expire);
    RUN_TEST(test_a_shown_warning_expires_3s_after_it_first_showed);
    RUN_TEST(test_a_shown_error_expires_5s_after_it_first_showed);
    RUN_TEST(test_expiry_also_applies_while_the_entry_is_still_shown_and_marked_again);
    RUN_TEST(test_a_clock_of_zero_still_counts_as_shown);
    RUN_TEST(test_a_critical_never_expires);
    RUN_TEST(test_expiry_across_millis_wrap);
    RUN_TEST(test_expire_bumps_revision_only_when_something_expired_and_keeps_order);
    RUN_TEST(test_mark_shown_does_not_bump_the_revision_and_ignores_unknown_serials);
    RUN_TEST(test_a_press_removes_a_critical_and_any_other_level);
    RUN_TEST(test_remove_of_an_unknown_serial_is_a_no_op);
    RUN_TEST(test_serials_are_unique_and_never_zero);
    RUN_TEST(test_a_serial_is_not_reused_after_removal);
    RUN_TEST(test_top_is_the_most_severe_then_the_oldest);
    RUN_TEST(test_report_does_not_expire_anything);
    RUN_TEST(test_clear_removes_everything_including_critical);
    RUN_TEST(test_clear_on_empty_log_does_not_bump_revision);
    RUN_TEST(test_at_out_of_range_returns_an_empty_entry);
    RUN_TEST(test_log_is_usable_again_after_clear);
    return UNITY_END();
}
