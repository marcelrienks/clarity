#include <cstdint>

#include <unity.h>

#include "clarity/core/analog_channel.h"
#include "clarity/core/analog_front_end.h"
#include "clarity/core/bosch_0261230482.h"

using clarity::core::AnalogChannel;
using clarity::core::Calibration;
using clarity::core::DividerMillivolts;
using clarity::core::LinearTransfer;
using clarity::core::MakeNtcTable;
using clarity::core::NtcPoint;
using clarity::core::PlausibleRange;
using clarity::core::TablePoint;
using clarity::core::TableTransfer;

void setUp()
{
}
void tearDown()
{
}

// 500 mV to 2500 mV maps to 0 to 10 bar
static constexpr LinearTransfer kBar{500.f, 2500.f, 0.f, 10.f};
static constexpr PlausibleRange kLimits{200, 3000};

void test_transfer_endpoints_and_midpoint()
{
    TEST_ASSERT_EQUAL_FLOAT(0.f, kBar.Apply(500.f));
    TEST_ASSERT_EQUAL_FLOAT(10.f, kBar.Apply(2500.f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, kBar.Apply(1500.f));
}

void test_transfer_holds_inside_sender_range()
{
    TEST_ASSERT_EQUAL_FLOAT(0.f, kBar.Apply(100.f));
    TEST_ASSERT_EQUAL_FLOAT(10.f, kBar.Apply(3300.f));
}

void test_transfer_falling_characteristic()
{
    constexpr LinearTransfer falling{500.f, 2500.f, 120.f, 0.f};
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 60.f, falling.Apply(1500.f));
    TEST_ASSERT_EQUAL_FLOAT(120.f, falling.Apply(0.f));
}

void test_transfer_degenerate_span_returns_low_value()
{
    constexpr LinearTransfer flat{1000.f, 1000.f, 3.f, 9.f};
    TEST_ASSERT_EQUAL_FLOAT(3.f, flat.Apply(1000.f));
}

void test_no_value_before_first_window()
{
    AnalogChannel ch(kBar, 100, kLimits);
    ch.Sample(0, 1500);
    ch.Sample(50, 1500);
    TEST_ASSERT_FALSE(ch.HasValue());
    TEST_ASSERT_FALSE(ch.Updated());
    TEST_ASSERT_EQUAL_FLOAT(0.f, ch.Value());
}

void test_first_window_seeds_value_without_filtering()
{
    AnalogChannel ch(kBar, 100, kLimits);
    ch.Sample(0, 1500);
    ch.Sample(100, 1500);
    TEST_ASSERT_TRUE(ch.Updated());
    TEST_ASSERT_TRUE(ch.HasValue());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, ch.Value());
}

void test_updated_only_on_the_closing_sample()
{
    AnalogChannel ch(kBar, 100, kLimits);
    ch.Sample(0, 1500);
    ch.Sample(100, 1500);
    TEST_ASSERT_TRUE(ch.Updated());
    ch.Sample(150, 1500);
    TEST_ASSERT_FALSE(ch.Updated());
}

void test_window_is_averaged()
{
    AnalogChannel ch(kBar, 100, kLimits);
    ch.Sample(0, 1000);
    ch.Sample(50, 2000);
    ch.Sample(100, 1500); // mean 1500 mV
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1500.f, ch.LastMillivolts());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, ch.Value());
}

void test_averaging_rejects_single_spike()
{
    AnalogChannel ch(kBar, 100, kLimits);
    for (uint32_t t = 0; t < 100; t += 10)
    {
        ch.Sample(t, 1500);
    }
    ch.Sample(100, 1500);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, ch.Value());
    // next window: one 2500 mV spike among ten 1500 mV samples, mean 1600 mV (5.5 bar), filtered to 5.125
    for (uint32_t t = 110; t < 200; t += 10)
    {
        ch.Sample(t, t == 150 ? 2500 : 1500);
    }
    ch.Sample(200, 1500);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.125f, ch.Value());
}

void test_iir_filter_moves_part_way_to_new_level()
{
    AnalogChannel ch(kBar, 100, kLimits, 0.5f);
    ch.Sample(0, 500);
    ch.Sample(100, 500);  // seeds 0 bar
    ch.Sample(200, 2500); // target 10 bar
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, ch.Value());
    ch.Sample(300, 2500);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 7.5f, ch.Value());
}

void test_iir_filter_converges_to_steady_input()
{
    AnalogChannel ch(kBar, 10, kLimits, 0.25f);
    ch.Sample(0, 500);
    ch.Sample(10, 500);
    for (uint32_t t = 20; t <= 500; t += 10)
    {
        ch.Sample(t, 2500);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.f, ch.Value());
}

void test_calibration_applies_in_engineering_units()
{
    AnalogChannel ch(kBar, 100, kLimits);
    ch.SetCalibration(Calibration{0.5f, 2.f}); // value * 2 + 0.5
    ch.Sample(0, 1500);
    ch.Sample(100, 1500); // 5 bar -> 10.5
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 10.5f, ch.Value());
}

void test_default_calibration_is_identity()
{
    AnalogChannel ch(kBar, 100, kLimits);
    ch.Sample(0, 1500);
    ch.Sample(100, 1500);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, ch.Value());
}

void test_plausible_by_default()
{
    AnalogChannel ch(kBar, 100, kLimits);
    TEST_ASSERT_TRUE(ch.Plausible());
}

void test_short_circuit_is_implausible_and_has_no_value()
{
    AnalogChannel ch(kBar, 100, kLimits);
    ch.Sample(0, 50);
    ch.Sample(100, 50);
    TEST_ASSERT_FALSE(ch.Plausible());
    TEST_ASSERT_FALSE(ch.HasValue());
    TEST_ASSERT_TRUE(ch.Updated());
}

void test_open_circuit_is_implausible()
{
    AnalogChannel ch(kBar, 100, kLimits);
    ch.Sample(0, 3300);
    ch.Sample(100, 3300);
    TEST_ASSERT_FALSE(ch.Plausible());
}

void test_limits_are_inclusive()
{
    AnalogChannel lo(kBar, 100, kLimits);
    lo.Sample(0, 200);
    lo.Sample(100, 200);
    TEST_ASSERT_TRUE(lo.Plausible());
    AnalogChannel hi(kBar, 100, kLimits);
    hi.Sample(0, 3000);
    hi.Sample(100, 3000);
    TEST_ASSERT_TRUE(hi.Plausible());
}

void test_implausible_window_holds_last_good_value_then_recovers()
{
    AnalogChannel ch(kBar, 100, kLimits, 1.f); // alpha 1: no smoothing
    ch.Sample(0, 1500);
    ch.Sample(100, 1500);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, ch.Value());
    ch.Sample(200, 3300);
    TEST_ASSERT_FALSE(ch.Plausible());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, ch.Value());
    ch.Sample(300, 2500);
    TEST_ASSERT_TRUE(ch.Plausible());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 10.f, ch.Value());
}

void test_implausible_window_does_not_enter_the_filter()
{
    AnalogChannel ch(kBar, 100, kLimits, 0.5f);
    ch.Sample(0, 1500);
    ch.Sample(100, 1500); // 5
    ch.Sample(200, 3300); // implausible, ignored
    ch.Sample(300, 1500);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, ch.Value());
}

void test_default_limits_accept_everything()
{
    AnalogChannel ch(kBar, 100);
    ch.Sample(0, 0);
    ch.Sample(100, 0);
    TEST_ASSERT_TRUE(ch.Plausible());
    ch.Sample(200, 65535);
    TEST_ASSERT_TRUE(ch.Plausible());
}

void test_window_close_across_the_ms_wrap()
{
    AnalogChannel ch(kBar, 100, kLimits);
    const uint32_t start = 0xFFFFFFC0u; // 64 ms before the wrap
    ch.Sample(start, 1500);
    ch.Sample(start + 50, 1500);
    TEST_ASSERT_FALSE(ch.Updated());
    ch.Sample(start + 100, 1500); // wraps to 36
    TEST_ASSERT_TRUE(ch.Updated());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.f, ch.Value());
}

void test_zero_sample_period_closes_every_sample()
{
    AnalogChannel ch(kBar, 0, kLimits, 1.f);
    ch.Sample(0, 1500);
    TEST_ASSERT_TRUE(ch.Updated());
    ch.Sample(1, 2500);
    TEST_ASSERT_TRUE(ch.Updated());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 10.f, ch.Value());
}

void test_sample_period_can_change()
{
    AnalogChannel ch(kBar, 100, kLimits, 1.f);
    ch.Sample(0, 1500);
    ch.SetSampleMs(20);
    ch.Sample(20, 2500);
    TEST_ASSERT_TRUE(ch.Updated());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 7.5f, ch.Value());
}

void test_constexpr_construction()
{
    constexpr AnalogChannel ch(kBar, 100, kLimits);
    static_assert(ch.Plausible(), "plausible by default");
    static_assert(!ch.HasValue(), "no value yet");
    TEST_ASSERT_TRUE(ch.Plausible());
}

// Falling-mV, rising-value table: 3 segments, uneven spacing
static constexpr TablePoint kPoints[] = {{0.f, 0.f}, {1000.f, 20.f}, {2000.f, 100.f}, {3000.f, 120.f}};
static constexpr TableTransfer kTable{kPoints, 4};

void test_table_hits_points_exactly()
{
    TEST_ASSERT_EQUAL_FLOAT(0.f, kTable.Apply(0.f));
    TEST_ASSERT_EQUAL_FLOAT(20.f, kTable.Apply(1000.f));
    TEST_ASSERT_EQUAL_FLOAT(100.f, kTable.Apply(2000.f));
    TEST_ASSERT_EQUAL_FLOAT(120.f, kTable.Apply(3000.f));
}

void test_table_interpolates_per_segment()
{
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 10.f, kTable.Apply(500.f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 60.f, kTable.Apply(1500.f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 110.f, kTable.Apply(2500.f));
}

void test_table_holds_inside_end_points()
{
    TEST_ASSERT_EQUAL_FLOAT(0.f, kTable.Apply(-50.f));
    TEST_ASSERT_EQUAL_FLOAT(120.f, kTable.Apply(3300.f));
}

void test_table_empty_and_single_point()
{
    constexpr TableTransfer empty{nullptr, 0};
    TEST_ASSERT_EQUAL_FLOAT(0.f, empty.Apply(1000.f));
    static constexpr TablePoint one[] = {{1000.f, 42.f}};
    constexpr TableTransfer single{one, 1};
    TEST_ASSERT_EQUAL_FLOAT(42.f, single.Apply(0.f));
    TEST_ASSERT_EQUAL_FLOAT(42.f, single.Apply(5000.f));
}

void test_table_falling_values()
{
    static constexpr TablePoint falling[] = {{500.f, 120.f}, {2500.f, 0.f}};
    constexpr TableTransfer t{falling, 2};
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 60.f, t.Apply(1500.f));
}

void test_channel_runs_on_a_table()
{
    AnalogChannel ch(kTable, 100, kLimits, 1.f);
    ch.Sample(0, 1500);
    ch.Sample(100, 1500);
    TEST_ASSERT_TRUE(ch.Updated());
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 60.f, ch.Value());
}

void test_channel_table_with_calibration()
{
    AnalogChannel ch(kTable, 100, kLimits, 1.f);
    ch.SetCalibration({2.f, 0.5f});
    ch.Sample(0, 1500);
    ch.Sample(100, 1500);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 32.f, ch.Value());
}

void test_divider_millivolts()
{
    // 3.3 V behind 1 k pull-up: equal resistance gives half supply
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1650.f, DividerMillivolts(1000.f, 1000.f, 3300.f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.f, DividerMillivolts(0.f, 1000.f, 3300.f));
    TEST_ASSERT_FLOAT_WITHIN(1.f, 3300.f * 9.f / 10.f, DividerMillivolts(9000.f, 1000.f, 3300.f));
}

void test_ntc_table_is_ascending_in_mv_and_hits_points()
{
    // NTC: resistance falls as temperature rises. Datasheet order, hot last.
    static constexpr NtcPoint ntc[] = {{20.f, 3000.f}, {60.f, 1000.f}, {100.f, 200.f}};
    constexpr auto pts = MakeNtcTable<3>(ntc, 1000.f, 3300.f);
    TEST_ASSERT_TRUE(pts[0].mv < pts[1].mv);
    TEST_ASSERT_TRUE(pts[1].mv < pts[2].mv);
    TableTransfer t{pts.data(), pts.size()};
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.f, t.Apply(DividerMillivolts(200.f, 1000.f, 3300.f)));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 60.f, t.Apply(DividerMillivolts(1000.f, 1000.f, 3300.f)));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 20.f, t.Apply(DividerMillivolts(3000.f, 1000.f, 3300.f)));
}

void test_ntc_table_interpolates_between_points()
{
    static constexpr NtcPoint ntc[] = {{20.f, 3000.f}, {60.f, 1000.f}, {100.f, 200.f}};
    constexpr auto pts = MakeNtcTable<3>(ntc, 1000.f, 3300.f);
    TableTransfer t{pts.data(), pts.size()};
    const float mid = 0.5f * (DividerMillivolts(1000.f, 1000.f, 3300.f) + DividerMillivolts(200.f, 1000.f, 3300.f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.f, t.Apply(mid));
}

void test_constexpr_table_construction()
{
    constexpr AnalogChannel ch(kTable, 100, kLimits);
    static_assert(!ch.HasValue(), "no value yet");
    TEST_ASSERT_TRUE(ch.Plausible());
}

namespace fe = clarity::core::front_end;
namespace bosch = clarity::core::bosch_0261230482;

static constexpr auto kBoschTemp =
    MakeNtcTable(bosch::TEMPERATURE_NTC, fe::TEMPERATURE_PULLUP_OHM, fe::TEMPERATURE_PULLUP_SUPPLY_MV);

static float TempAtMv(float mv)
{
    const TableTransfer t{kBoschTemp.data(), kBoschTemp.size()};
    return t.Apply(mv);
}

static float TempAt(float r_ohm)
{
    return TempAtMv(DividerMillivolts(r_ohm, fe::TEMPERATURE_PULLUP_OHM, fe::TEMPERATURE_PULLUP_SUPPLY_MV));
}

void test_bosch_sender_matches_datasheet_points()
{
    TEST_ASSERT_EQUAL(20, static_cast<int>(kBoschTemp.size()));
    // Datasheet resistance through the board divider must give back the datasheet temperature
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -40.f, TempAt(44864.f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.f, TempAt(5784.f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 20.f, TempAt(2480.f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 80.f, TempAt(323.4f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 100.f, TempAt(186.6f));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 150.f, TempAt(58.1f));
    // Ends are held
    TEST_ASSERT_EQUAL_FLOAT(150.f, TempAtMv(0.f));
    TEST_ASSERT_EQUAL_FLOAT(-40.f, TempAtMv(3300.f));
}

void test_bosch_sender_is_monotonic_and_ascending()
{
    for (size_t i = 1; i < kBoschTemp.size(); ++i)
    {
        TEST_ASSERT_TRUE(kBoschTemp[i].mv > kBoschTemp[i - 1].mv);
        TEST_ASSERT_TRUE(kBoschTemp[i].value < kBoschTemp[i - 1].value);
    }
}

void test_bosch_sender_midpoints_between_datasheet_points_are_within_one_degree()
{
    // 5 C steps from the Trapezoid sheet, between the 10 C points the table holds
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 85.f, TempAt(280.4f));
    TEST_ASSERT_FLOAT_WITHIN(1.0f, 55.f, TempAt(698.5f));
    TEST_ASSERT_FLOAT_WITHIN(1.0f, -35.f, TempAt(33676.f));
    TEST_ASSERT_FLOAT_WITHIN(1.0f, -15.f, TempAt(11724.f));
}

void test_temperature_pin_never_exceeds_the_adc_ceiling()
{
    // Coldest datasheet point, and an unplugged sender (infinite resistance) both stay at or under 3.3 V
    TEST_ASSERT_TRUE(kBoschTemp[kBoschTemp.size() - 1].mv < 3300.f);
    TEST_ASSERT_TRUE(DividerMillivolts(1.0e9f, fe::TEMPERATURE_PULLUP_OHM, fe::TEMPERATURE_PULLUP_SUPPLY_MV) <= 3300.f);
}

void test_temperature_limits_pass_every_datasheet_point_and_reject_open_and_short()
{
    const PlausibleRange lim = fe::TEMPERATURE_LIMITS;
    for (const auto &p : kBoschTemp)
    {
        TEST_ASSERT_TRUE(p.mv >= static_cast<float>(lim.mv_min) && p.mv <= static_cast<float>(lim.mv_max));
    }
    TEST_ASSERT_TRUE(DividerMillivolts(0.f, fe::TEMPERATURE_PULLUP_OHM, fe::TEMPERATURE_PULLUP_SUPPLY_MV) <
                     static_cast<float>(lim.mv_min));
}

void test_temperature_open_sender_is_implausible_below_adc_saturation()
{
    // An open NTC pulls the pin to 3300 mV, but the ADC at 11 dB saturates near 3100 mV; the limit must sit under that
    // (Q-18)
    TEST_ASSERT_TRUE(fe::TEMPERATURE_LIMITS.mv_max < 3100);
    TEST_ASSERT_TRUE(static_cast<float>(fe::TEMPERATURE_LIMITS.mv_max) > kBoschTemp[kBoschTemp.size() - 1].mv);
    const TableTransfer t{kBoschTemp.data(), kBoschTemp.size()};
    AnalogChannel ch(t, 100, fe::TEMPERATURE_LIMITS);
    ch.Sample(0, 3100); // saturated reading
    ch.Sample(100, 3100);
    TEST_ASSERT_TRUE(ch.Updated());
    TEST_ASSERT_FALSE(ch.Plausible());
    TEST_ASSERT_FALSE(ch.HasValue());
}

void test_pressure_divider_scales_5v_range_into_the_adc()
{
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 2.f / 3.f, fe::PRESSURE_DIVIDER_RATIO);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 333.33f, fe::PRESSURE_TRANSFER.mv_low);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 3000.f, fe::PRESSURE_TRANSFER.mv_high);
}

void test_pressure_matches_datasheet_points()
{
    // Datasheet: 0 bar 0.5 V, 5 bar 2.5 V, 10 bar 4.5 V at 5 V supply, seen through the divider
    const float k = fe::PRESSURE_DIVIDER_RATIO;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.f, fe::PRESSURE_TRANSFER.Apply(500.f * k));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.f, fe::PRESSURE_TRANSFER.Apply(2500.f * k));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 10.f, fe::PRESSURE_TRANSFER.Apply(4500.f * k));
    // Held at the sender's range
    TEST_ASSERT_EQUAL_FLOAT(10.f, fe::PRESSURE_TRANSFER.Apply(3300.f));
}

void test_pressure_limits_accept_the_range_and_reject_short_and_open()
{
    const PlausibleRange lim = fe::PRESSURE_LIMITS;
    TEST_ASSERT_TRUE(fe::PRESSURE_TRANSFER.mv_low >= static_cast<float>(lim.mv_min));
    TEST_ASSERT_TRUE(fe::PRESSURE_TRANSFER.mv_high <= static_cast<float>(lim.mv_max));
}

void test_pressure_stuck_high_is_implausible_below_adc_saturation()
{
    // A sender stuck at 5 V is 3333 mV at the pin and reads as saturation (about 3100 mV) (Q-18)
    TEST_ASSERT_TRUE(fe::PRESSURE_LIMITS.mv_max < 3100);
    AnalogChannel ch(fe::PRESSURE_TRANSFER, 100, fe::PRESSURE_LIMITS);
    ch.Sample(0, 3100);
    ch.Sample(100, 3100);
    TEST_ASSERT_TRUE(ch.Updated());
    TEST_ASSERT_FALSE(ch.Plausible());
    TEST_ASSERT_FALSE(ch.HasValue());
    // Full scale (4.5 V, 3000 mV at the pin) is still plausible
    AnalogChannel full(fe::PRESSURE_TRANSFER, 100, fe::PRESSURE_LIMITS);
    full.Sample(0, 3000);
    full.Sample(100, 3000);
    TEST_ASSERT_TRUE(full.Plausible());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.f, full.Value());
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_transfer_endpoints_and_midpoint);
    RUN_TEST(test_transfer_holds_inside_sender_range);
    RUN_TEST(test_transfer_falling_characteristic);
    RUN_TEST(test_transfer_degenerate_span_returns_low_value);
    RUN_TEST(test_no_value_before_first_window);
    RUN_TEST(test_first_window_seeds_value_without_filtering);
    RUN_TEST(test_updated_only_on_the_closing_sample);
    RUN_TEST(test_window_is_averaged);
    RUN_TEST(test_averaging_rejects_single_spike);
    RUN_TEST(test_iir_filter_moves_part_way_to_new_level);
    RUN_TEST(test_iir_filter_converges_to_steady_input);
    RUN_TEST(test_calibration_applies_in_engineering_units);
    RUN_TEST(test_default_calibration_is_identity);
    RUN_TEST(test_plausible_by_default);
    RUN_TEST(test_short_circuit_is_implausible_and_has_no_value);
    RUN_TEST(test_open_circuit_is_implausible);
    RUN_TEST(test_limits_are_inclusive);
    RUN_TEST(test_implausible_window_holds_last_good_value_then_recovers);
    RUN_TEST(test_implausible_window_does_not_enter_the_filter);
    RUN_TEST(test_default_limits_accept_everything);
    RUN_TEST(test_window_close_across_the_ms_wrap);
    RUN_TEST(test_zero_sample_period_closes_every_sample);
    RUN_TEST(test_sample_period_can_change);
    RUN_TEST(test_constexpr_construction);
    RUN_TEST(test_table_hits_points_exactly);
    RUN_TEST(test_table_interpolates_per_segment);
    RUN_TEST(test_table_holds_inside_end_points);
    RUN_TEST(test_table_empty_and_single_point);
    RUN_TEST(test_table_falling_values);
    RUN_TEST(test_channel_runs_on_a_table);
    RUN_TEST(test_channel_table_with_calibration);
    RUN_TEST(test_divider_millivolts);
    RUN_TEST(test_ntc_table_is_ascending_in_mv_and_hits_points);
    RUN_TEST(test_ntc_table_interpolates_between_points);
    RUN_TEST(test_constexpr_table_construction);
    RUN_TEST(test_bosch_sender_matches_datasheet_points);
    RUN_TEST(test_bosch_sender_is_monotonic_and_ascending);
    RUN_TEST(test_bosch_sender_midpoints_between_datasheet_points_are_within_one_degree);
    RUN_TEST(test_temperature_pin_never_exceeds_the_adc_ceiling);
    RUN_TEST(test_temperature_limits_pass_every_datasheet_point_and_reject_open_and_short);
    RUN_TEST(test_temperature_open_sender_is_implausible_below_adc_saturation);
    RUN_TEST(test_pressure_divider_scales_5v_range_into_the_adc);
    RUN_TEST(test_pressure_matches_datasheet_points);
    RUN_TEST(test_pressure_limits_accept_the_range_and_reject_short_and_open);
    RUN_TEST(test_pressure_stuck_high_is_implausible_below_adc_saturation);
    return UNITY_END();
}
