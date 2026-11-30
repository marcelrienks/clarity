#include <cstdint>
#include <cstring>

#include <unity.h>

#include "clarity/core/in_memory_key_value_store.h"
#include "clarity/core/settings_store.h"

using namespace clarity::core;
using namespace clarity::core::settings_keys;

void setUp()
{
}
void tearDown()
{
}

static_assert(FitsKeyLimit(SYSTEM) && FitsKeyLimit(META) && FitsKeyLimit(DEADBAND), "keys fit");
static_assert(!FitsKeyLimit("oil_pressure_component.deadband_percent"), "the old dotted key never fit");

static void MarkMigrated(InMemoryKeyValueStore &kv)
{
    kv.PutInt32(META, SCHEMA, CURRENT_SCHEMA);
}

/// Device as shipped before the restructure (§2.5): every value stored under its legacy name and type.
/// Offset, scale, rate and debounce hold user-chosen values that never took effect.
static void FillLegacyDevice(InMemoryKeyValueStore &kv)
{
    kv.PutString("cfg_system", "default_panel", "ConfigPanel");
    kv.PutInt32("cfg_system", "update_rate", 1000);
    kv.PutBool("cfg_system", "show_splash", false);
    kv.PutInt32("cfg_style_manag", "brightness", 40);
    kv.PutString("cfg_style_manag", "theme", "Night"); // removed setting, left alone (Q-05)
    kv.PutString("cfg_oil_pressur", "unit", "PSI");
    kv.PutInt32("cfg_oil_pressur", "update_rate", 250);
    kv.PutFloat("cfg_oil_pressur", "offset", 1.0f);
    kv.PutFloat("cfg_oil_pressur", "scale", 1.05f);
    kv.PutString("cfg_oil_tempera", "unit", "F");
    kv.PutInt32("cfg_oil_tempera", "update_rate", 2000);
    kv.PutFloat("cfg_oil_tempera", "offset", -2.0f);
    kv.PutFloat("cfg_oil_tempera", "scale", 0.95f);
    kv.PutInt32("cfg_button_sens", "debounce_ms", 600);
    kv.PutInt32("cfg_button_sens", "long_press_ms", 2000);
    kv.PutString("cfg_splash_pane", "duration", "2500");
}

// ---- defaults ----

void test_fresh_device_loads_defaults_and_records_schema()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    SettingsLoadReport r;
    const Settings s = store.Load(&r);
    const Settings d;
    TEST_ASSERT_TRUE(r.migrated);
    TEST_ASSERT_FALSE(r.writeFailed);
    TEST_ASSERT_EQUAL_UINT8(0, r.rewritten);
    TEST_ASSERT_TRUE(s.defaultPanel == PanelId::Oil);
    TEST_ASSERT_TRUE(s.showSplash);
    TEST_ASSERT_EQUAL_UINT8(100, s.brightnessPct);
    TEST_ASSERT_EQUAL_UINT16(50, s.debounceMs);
    TEST_ASSERT_EQUAL_UINT16(1500, s.longPressMs);
    TEST_ASSERT_EQUAL_UINT16(1500, s.splashMs);
    TEST_ASSERT_EQUAL_UINT16(500, s.pressure.sampleMs);
    TEST_ASSERT_EQUAL_UINT8(3, s.temperature.deadbandPct);
    TEST_ASSERT_TRUE(d.pressure.unit == PressureUnit::Bar);
    int32_t schema = 0;
    TEST_ASSERT_TRUE(kv.GetInt32(META, SCHEMA, schema));
    TEST_ASSERT_EQUAL_INT32(1, schema);
}

// ---- legacy device fixture ----

void test_legacy_device_live_settings_load_identically()
{
    InMemoryKeyValueStore kv;
    FillLegacyDevice(kv);
    SettingsStore store(kv);
    const Settings s = store.Load();
    TEST_ASSERT_TRUE(s.defaultPanel == PanelId::Config);
    TEST_ASSERT_FALSE(s.showSplash);
    TEST_ASSERT_TRUE(s.pressure.unit == PressureUnit::Psi);
    TEST_ASSERT_TRUE(s.temperature.unit == TemperatureUnit::Fahrenheit);
    TEST_ASSERT_EQUAL_UINT16(2000, s.longPressMs);
    TEST_ASSERT_EQUAL_UINT16(2500, s.splashMs); // parsed from the stored string
}

void test_migration_1_resets_dead_settings_and_removes_system_rate()
{
    InMemoryKeyValueStore kv;
    FillLegacyDevice(kv);
    SettingsStore store(kv);
    const Settings s = store.Load();
    TEST_ASSERT_EQUAL_UINT8(100, s.brightnessPct);
    TEST_ASSERT_EQUAL_UINT16(50, s.debounceMs);
    TEST_ASSERT_EQUAL_UINT16(500, s.pressure.sampleMs);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, s.pressure.offset);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, s.pressure.scale);
    TEST_ASSERT_EQUAL_UINT16(500, s.temperature.sampleMs);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, s.temperature.offset);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, s.temperature.scale);
    int32_t v;
    float f;
    TEST_ASSERT_FALSE(kv.GetInt32("cfg_system", "update_rate", v));
    TEST_ASSERT_FALSE(kv.GetInt32("cfg_style_manag", "brightness", v));
    TEST_ASSERT_FALSE(kv.GetFloat("cfg_oil_pressur", "offset", f));
    // the removed theme setting stays in NVS, ignored
    char buf[8];
    TEST_ASSERT_TRUE(kv.GetString("cfg_style_manag", "theme", buf, sizeof(buf)));
}

void test_migration_runs_once_so_later_user_edits_survive()
{
    InMemoryKeyValueStore kv;
    FillLegacyDevice(kv);
    SettingsStore store(kv);
    Settings s = store.Load();
    s.brightnessPct = 40;
    s.pressure.offset = 0.5f;
    s.debounceMs = 100;
    TEST_ASSERT_TRUE(store.Save(s));
    SettingsLoadReport r;
    const Settings again = store.Load(&r);
    TEST_ASSERT_FALSE(r.migrated);
    TEST_ASSERT_EQUAL_UINT8(40, again.brightnessPct);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, again.pressure.offset);
    TEST_ASSERT_EQUAL_UINT16(100, again.debounceMs);
}

void test_failed_migration_does_not_record_schema_and_retries()
{
    InMemoryKeyValueStore kv;
    FillLegacyDevice(kv);
    kv.SetFailWrites(true);
    SettingsStore store(kv);
    SettingsLoadReport r;
    store.Load(&r);
    TEST_ASSERT_FALSE(r.migrated);
    TEST_ASSERT_TRUE(r.writeFailed);
    int32_t schema;
    TEST_ASSERT_FALSE(kv.GetInt32(META, SCHEMA, schema));
    kv.SetFailWrites(false);
    store.Load(&r);
    TEST_ASSERT_TRUE(r.migrated);
    TEST_ASSERT_FALSE(r.writeFailed);
}

// ---- validation ----

void test_invalid_values_fall_back_and_are_rewritten()
{
    InMemoryKeyValueStore kv;
    MarkMigrated(kv);
    kv.PutString("cfg_system", "default_panel", "DiagnosticPanel"); // D-07
    kv.PutInt32("cfg_style_manag", "brightness", 55);               // not on the 10 step list
    kv.PutString("cfg_oil_pressur", "unit", "Furlongs");
    kv.PutInt32("cfg_oil_pressur", "update_rate", 123);
    kv.PutFloat("cfg_oil_pressur", "offset", 99.0f);
    kv.PutInt32("cfg_oil_pressur", "deadband", 7);
    kv.PutInt32("cfg_button_sens", "debounce_ms", 400); // old option, no longer offered (Q-04)
    kv.PutString("cfg_splash_pane", "duration", "fast");
    SettingsStore store(kv);
    SettingsLoadReport r;
    const Settings s = store.Load(&r);
    TEST_ASSERT_EQUAL_UINT8(7, r.rewritten);
    TEST_ASSERT_FALSE(r.writeFailed);
    TEST_ASSERT_TRUE(s.defaultPanel == PanelId::Oil);
    TEST_ASSERT_EQUAL_UINT8(100, s.brightnessPct);
    TEST_ASSERT_TRUE(s.pressure.unit == PressureUnit::Bar);
    TEST_ASSERT_EQUAL_UINT16(500, s.pressure.sampleMs);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, s.pressure.offset);
    TEST_ASSERT_EQUAL_UINT8(3, s.pressure.deadbandPct);
    TEST_ASSERT_EQUAL_UINT16(50, s.debounceMs);
    TEST_ASSERT_EQUAL_UINT16(1500, s.splashMs);
    // rewritten: a second load finds nothing to fix
    store.Load(&r);
    TEST_ASSERT_EQUAL_UINT8(0, r.rewritten);
    char buf[16];
    TEST_ASSERT_TRUE(kv.GetString("cfg_system", "default_panel", buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("OemOilPanel", buf);
    TEST_ASSERT_TRUE(kv.GetString("cfg_splash_pane", "duration", buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("1500", buf);
}

void test_splash_duration_string_must_be_a_whole_number()
{
    const char *bad[] = {"", "1500ms", " 1500", "-1500", "99999999999", "1600"};
    for (const char *b : bad)
    {
        InMemoryKeyValueStore kv;
        MarkMigrated(kv);
        kv.PutString("cfg_splash_pane", "duration", b);
        SettingsStore store(kv);
        SettingsLoadReport r;
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(1500, store.Load(&r).splashMs, b);
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(1, r.rewritten, b);
    }
}

void test_wrong_stored_type_loads_default()
{
    InMemoryKeyValueStore kv;
    MarkMigrated(kv);
    kv.PutString("cfg_style_manag", "brightness", "40"); // int expected
    kv.PutInt32("cfg_system", "show_splash", 0);         // bool expected
    SettingsStore store(kv);
    const Settings s = store.Load();
    TEST_ASSERT_EQUAL_UINT8(100, s.brightnessPct);
    TEST_ASSERT_TRUE(s.showSplash);
}

// ---- save ----

void test_save_load_round_trip_uses_legacy_names_and_types()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    Settings s;
    s.defaultPanel = PanelId::Config;
    s.showSplash = false;
    s.brightnessPct = 30;
    s.pressure = {PressureUnit::Kpa, 1000, -0.5f, 1.1f, 5};
    s.temperature = {TemperatureUnit::Fahrenheit, 250, 2.0f, 0.9f, 1};
    s.debounceMs = 20;
    s.longPressMs = 3000;
    s.splashMs = 1750;
    TEST_ASSERT_TRUE(store.Save(s));
    const Settings l = store.Load();
    TEST_ASSERT_TRUE(l.defaultPanel == PanelId::Config);
    TEST_ASSERT_FALSE(l.showSplash);
    TEST_ASSERT_EQUAL_UINT8(30, l.brightnessPct);
    TEST_ASSERT_TRUE(l.pressure.unit == PressureUnit::Kpa);
    TEST_ASSERT_EQUAL_UINT16(1000, l.pressure.sampleMs);
    TEST_ASSERT_EQUAL_FLOAT(-0.5f, l.pressure.offset);
    TEST_ASSERT_EQUAL_FLOAT(1.1f, l.pressure.scale);
    TEST_ASSERT_EQUAL_UINT8(5, l.pressure.deadbandPct);
    TEST_ASSERT_TRUE(l.temperature.unit == TemperatureUnit::Fahrenheit);
    TEST_ASSERT_EQUAL_UINT16(250, l.temperature.sampleMs);
    TEST_ASSERT_EQUAL_UINT8(1, l.temperature.deadbandPct);
    TEST_ASSERT_EQUAL_UINT16(20, l.debounceMs);
    TEST_ASSERT_EQUAL_UINT16(3000, l.longPressMs);
    TEST_ASSERT_EQUAL_UINT16(1750, l.splashMs);
    char buf[8];
    TEST_ASSERT_TRUE(kv.GetString("cfg_splash_pane", "duration", buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("1750", buf);
    TEST_ASSERT_TRUE(kv.GetString("cfg_oil_pressur", "unit", buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("kPa", buf);
    int32_t d;
    TEST_ASSERT_TRUE(kv.GetInt32("cfg_oil_pressur", "deadband", d)); // D-05e: saving it now works
    TEST_ASSERT_EQUAL_INT32(5, d);
}

void test_save_reports_failed_writes()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    kv.SetFailWrites(true);
    TEST_ASSERT_FALSE(store.Save(Settings{}));
}

void test_settings_compare_every_field()
{
    clarity::core::Settings a;
    clarity::core::Settings b;
    TEST_ASSERT_TRUE(a == b);
    b.pressure.deadbandPct = 5;
    TEST_ASSERT_TRUE(a != b);
    b = a;
    b.temperature.offset = 0.5f;
    TEST_ASSERT_TRUE(a != b);
    b = a;
    b.debounceMs = 100;
    TEST_ASSERT_TRUE(a != b);
    b = a;
    b.brightnessPct = 40;
    TEST_ASSERT_TRUE(a != b);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_settings_compare_every_field);
    RUN_TEST(test_fresh_device_loads_defaults_and_records_schema);
    RUN_TEST(test_legacy_device_live_settings_load_identically);
    RUN_TEST(test_migration_1_resets_dead_settings_and_removes_system_rate);
    RUN_TEST(test_migration_runs_once_so_later_user_edits_survive);
    RUN_TEST(test_failed_migration_does_not_record_schema_and_retries);
    RUN_TEST(test_invalid_values_fall_back_and_are_rewritten);
    RUN_TEST(test_splash_duration_string_must_be_a_whole_number);
    RUN_TEST(test_wrong_stored_type_loads_default);
    RUN_TEST(test_save_load_round_trip_uses_legacy_names_and_types);
    RUN_TEST(test_save_reports_failed_writes);
    return UNITY_END();
}
