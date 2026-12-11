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

/// Device as shipped before the settings migration: every value stored under its legacy name and type.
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
    TEST_ASSERT_FALSE(r.write_failed);
    TEST_ASSERT_EQUAL_UINT8(0, r.rewritten);
    TEST_ASSERT_TRUE(s.show_splash);
    TEST_ASSERT_EQUAL_UINT8(100, s.brightness_pct);
    TEST_ASSERT_EQUAL_UINT16(50, s.debounce_ms);
    TEST_ASSERT_EQUAL_UINT16(1500, s.long_press_ms);
    TEST_ASSERT_EQUAL_UINT16(1500, s.splash_ms);
    TEST_ASSERT_EQUAL_UINT16(500, s.pressure.sample_ms);
    TEST_ASSERT_EQUAL_UINT8(3, s.temperature.deadband_pct);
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
    TEST_ASSERT_FALSE(s.show_splash);
    TEST_ASSERT_TRUE(s.pressure.unit == PressureUnit::Psi);
    TEST_ASSERT_TRUE(s.temperature.unit == TemperatureUnit::Fahrenheit);
    TEST_ASSERT_EQUAL_UINT16(2000, s.long_press_ms);
    TEST_ASSERT_EQUAL_UINT16(2500, s.splash_ms); // parsed from the stored string
}

void test_migration_1_resets_dead_settings_and_removes_system_rate()
{
    InMemoryKeyValueStore kv;
    FillLegacyDevice(kv);
    SettingsStore store(kv);
    const Settings s = store.Load();
    TEST_ASSERT_EQUAL_UINT8(100, s.brightness_pct);
    TEST_ASSERT_EQUAL_UINT16(50, s.debounce_ms);
    TEST_ASSERT_EQUAL_UINT16(500, s.pressure.sample_ms);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, s.pressure.offset);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, s.pressure.scale);
    TEST_ASSERT_EQUAL_UINT16(500, s.temperature.sample_ms);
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
    s.brightness_pct = 40;
    s.pressure.offset = 0.5f;
    s.debounce_ms = 100;
    TEST_ASSERT_TRUE(store.Save(s));
    SettingsLoadReport r;
    const Settings again = store.Load(&r);
    TEST_ASSERT_FALSE(r.migrated);
    TEST_ASSERT_EQUAL_UINT8(40, again.brightness_pct);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, again.pressure.offset);
    TEST_ASSERT_EQUAL_UINT16(100, again.debounce_ms);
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
    TEST_ASSERT_TRUE(r.write_failed);
    int32_t schema;
    TEST_ASSERT_FALSE(kv.GetInt32(META, SCHEMA, schema));
    kv.SetFailWrites(false);
    store.Load(&r);
    TEST_ASSERT_TRUE(r.migrated);
    TEST_ASSERT_FALSE(r.write_failed);
}

// ---- validation ----

void test_invalid_values_fall_back_and_are_rewritten()
{
    InMemoryKeyValueStore kv;
    MarkMigrated(kv);
    kv.PutInt32("cfg_style_manag", "brightness", 55); // not on the 10 step list
    kv.PutString("cfg_oil_pressur", "unit", "Furlongs");
    kv.PutInt32("cfg_oil_pressur", "update_rate", 123);
    kv.PutFloat("cfg_oil_pressur", "offset", 99.0f);
    kv.PutInt32("cfg_oil_pressur", "deadband", 7);
    kv.PutInt32("cfg_button_sens", "debounce_ms", 400); // old option, no longer offered (Q-04)
    kv.PutString("cfg_splash_pane", "duration", "fast");
    SettingsStore store(kv);
    SettingsLoadReport r;
    const Settings s = store.Load(&r);
    TEST_ASSERT_EQUAL_UINT8(6, r.rewritten);
    TEST_ASSERT_FALSE(r.write_failed);
    TEST_ASSERT_EQUAL_UINT8(100, s.brightness_pct);
    TEST_ASSERT_TRUE(s.pressure.unit == PressureUnit::Bar);
    TEST_ASSERT_EQUAL_UINT16(500, s.pressure.sample_ms);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, s.pressure.offset);
    TEST_ASSERT_EQUAL_UINT8(3, s.pressure.deadband_pct);
    TEST_ASSERT_EQUAL_UINT16(50, s.debounce_ms);
    TEST_ASSERT_EQUAL_UINT16(1500, s.splash_ms);
    // rewritten: a second load finds nothing to fix
    store.Load(&r);
    TEST_ASSERT_EQUAL_UINT8(0, r.rewritten);
    char buf[16];
    TEST_ASSERT_TRUE(kv.GetString("cfg_splash_pane", "duration", buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("1500", buf);
}

/// V-04 (Q-43): a v2 store holds `default_panel`; it is no longer read, rewritten or removed
void test_a_v2_default_panel_is_ignored_and_left_in_place()
{
    const char *stored[] = {"ConfigPanel", "OemOilPanel", "DiagnosticPanel"};
    for (const char *name : stored)
    {
        InMemoryKeyValueStore kv;
        MarkMigrated(kv);
        kv.PutString("cfg_system", "default_panel", name);
        SettingsStore store(kv);
        SettingsLoadReport r;
        const Settings s = store.Load(&r);
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(0, r.rewritten, name);
        TEST_ASSERT_TRUE_MESSAGE(s == Settings{}, name);
        TEST_ASSERT_TRUE_MESSAGE(store.Save(s), name);
        char buf[24];
        TEST_ASSERT_TRUE_MESSAGE(kv.GetString("cfg_system", "default_panel", buf, sizeof(buf)), name);
        TEST_ASSERT_EQUAL_STRING(name, buf);
    }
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
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(1500, store.Load(&r).splash_ms, b);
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
    TEST_ASSERT_EQUAL_UINT8(100, s.brightness_pct);
    TEST_ASSERT_TRUE(s.show_splash);
}

// ---- save ----

void test_save_load_round_trip_uses_legacy_names_and_types()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    Settings s;
    s.show_splash = false;
    s.brightness_pct = 30;
    s.pressure = {PressureUnit::Kpa, 1000, -0.5f, 1.1f, 5};
    s.temperature = {TemperatureUnit::Fahrenheit, 250, 2.0f, 0.9f, 1};
    s.debounce_ms = 20;
    s.long_press_ms = 3000;
    s.splash_ms = 1750;
    TEST_ASSERT_TRUE(store.Save(s));
    const Settings l = store.Load();
    TEST_ASSERT_FALSE(l.show_splash);
    TEST_ASSERT_EQUAL_UINT8(30, l.brightness_pct);
    TEST_ASSERT_TRUE(l.pressure.unit == PressureUnit::Kpa);
    TEST_ASSERT_EQUAL_UINT16(1000, l.pressure.sample_ms);
    TEST_ASSERT_EQUAL_FLOAT(-0.5f, l.pressure.offset);
    TEST_ASSERT_EQUAL_FLOAT(1.1f, l.pressure.scale);
    TEST_ASSERT_EQUAL_UINT8(5, l.pressure.deadband_pct);
    TEST_ASSERT_TRUE(l.temperature.unit == TemperatureUnit::Fahrenheit);
    TEST_ASSERT_EQUAL_UINT16(250, l.temperature.sample_ms);
    TEST_ASSERT_EQUAL_UINT8(1, l.temperature.deadband_pct);
    TEST_ASSERT_EQUAL_UINT16(20, l.debounce_ms);
    TEST_ASSERT_EQUAL_UINT16(3000, l.long_press_ms);
    TEST_ASSERT_EQUAL_UINT16(1750, l.splash_ms);
    char buf[8];
    TEST_ASSERT_TRUE(kv.GetString("cfg_splash_pane", "duration", buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("1750", buf);
    TEST_ASSERT_TRUE(kv.GetString("cfg_oil_pressur", "unit", buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("kPa", buf);
    int32_t d;
    TEST_ASSERT_TRUE(kv.GetInt32("cfg_oil_pressur", "deadband", d)); // saving it now works
    TEST_ASSERT_EQUAL_INT32(5, d);
}

void test_save_reports_failed_writes()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    kv.SetFailWrites(true);
    TEST_ASSERT_FALSE(store.Save(Settings{}));
}

// ---- Save writes only what changed ----

void test_save_after_load_writes_only_the_changed_field()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    Settings s = store.Load();
    const size_t before = kv.WriteCount();

    TEST_ASSERT_TRUE(store.Save(s)); // nothing changed
    TEST_ASSERT_EQUAL_UINT32(before, kv.WriteCount());

    s.brightness_pct = 40;
    TEST_ASSERT_TRUE(store.Save(s));
    TEST_ASSERT_EQUAL_UINT32(before + 1, kv.WriteCount());

    s.pressure.offset = 0.5f;
    s.temperature.deadband_pct = 5;
    TEST_ASSERT_TRUE(store.Save(s));
    TEST_ASSERT_EQUAL_UINT32(before + 3, kv.WriteCount());

    // The values did reach the store
    int32_t b = 0;
    TEST_ASSERT_TRUE(kv.GetInt32(STYLE, BRIGHTNESS, b));
    TEST_ASSERT_EQUAL_INT32(40, b);
    float o = 0.f;
    TEST_ASSERT_TRUE(kv.GetFloat(PRESSURE, OFFSET, o));
    TEST_ASSERT_EQUAL_FLOAT(0.5f, o);
}

void test_saving_the_same_value_twice_writes_once()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    Settings s = store.Load();
    s.long_press_ms = 3000;
    TEST_ASSERT_TRUE(store.Save(s));
    const size_t after_first = kv.WriteCount();
    TEST_ASSERT_TRUE(store.Save(s));
    TEST_ASSERT_EQUAL_UINT32(after_first, kv.WriteCount());
}

void test_a_value_changed_back_is_written_again()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    Settings s = store.Load();
    const Settings original = s;
    s.debounce_ms = 100;
    TEST_ASSERT_TRUE(store.Save(s));
    TEST_ASSERT_TRUE(store.Save(original));
    int32_t d = 0;
    TEST_ASSERT_TRUE(kv.GetInt32(BUTTON, DEBOUNCE, d));
    TEST_ASSERT_EQUAL_INT32(original.debounce_ms, d);
}

void test_save_before_any_load_writes_every_field()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    TEST_ASSERT_TRUE(store.Save(Settings{}));
    // 2 system and style fields, 5 per sensor twice, 3 button and splash fields, and the schema marker
    TEST_ASSERT_EQUAL_UINT32(2 + 10 + 3 + 1, kv.WriteCount());
    TEST_ASSERT_TRUE(store.Save(Settings{}));
    TEST_ASSERT_EQUAL_UINT32(2 + 10 + 3 + 1, kv.WriteCount()); // and then only changes
}

void test_a_failed_write_is_tried_again_by_the_next_save()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    Settings s = store.Load();
    s.brightness_pct = 40;
    kv.SetFailWrites(true);
    TEST_ASSERT_FALSE(store.Save(s));
    kv.SetFailWrites(false);
    TEST_ASSERT_TRUE(store.Save(s)); // the same settings: the field is written now
    int32_t b = 0;
    TEST_ASSERT_TRUE(kv.GetInt32(STYLE, BRIGHTNESS, b));
    TEST_ASSERT_EQUAL_INT32(40, b);
}

void test_a_failed_first_save_without_load_is_retried_in_full()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    kv.SetFailWrites(true);
    TEST_ASSERT_FALSE(store.Save(Settings{}));
    kv.SetFailWrites(false);
    TEST_ASSERT_TRUE(store.Save(Settings{})); // equal to the defaults, but never stored: written now
    TEST_ASSERT_EQUAL_UINT32(2 + 10 + 3 + 1, kv.WriteCount());
}

void test_the_schema_marker_is_written_when_a_migration_could_not_record_it()
{
    InMemoryKeyValueStore kv;
    SettingsStore store(kv);
    kv.SetFailWrites(true);
    SettingsLoadReport r;
    Settings s = store.Load(&r); // the migration cannot record the schema
    TEST_ASSERT_FALSE(r.migrated);
    kv.SetFailWrites(false);
    TEST_ASSERT_TRUE(store.Save(s)); // no setting changed, but the marker is still missing
    int32_t schema = 0;
    TEST_ASSERT_TRUE(kv.GetInt32(META, SCHEMA, schema));
    TEST_ASSERT_EQUAL_INT32(CURRENT_SCHEMA, schema);
}

void test_settings_compare_every_field()
{
    clarity::core::Settings a;
    clarity::core::Settings b;
    TEST_ASSERT_TRUE(a == b);
    b.pressure.deadband_pct = 5;
    TEST_ASSERT_TRUE(a != b);
    b = a;
    b.temperature.offset = 0.5f;
    TEST_ASSERT_TRUE(a != b);
    b = a;
    b.debounce_ms = 100;
    TEST_ASSERT_TRUE(a != b);
    b = a;
    b.brightness_pct = 40;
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
    RUN_TEST(test_a_v2_default_panel_is_ignored_and_left_in_place);
    RUN_TEST(test_splash_duration_string_must_be_a_whole_number);
    RUN_TEST(test_wrong_stored_type_loads_default);
    RUN_TEST(test_save_load_round_trip_uses_legacy_names_and_types);
    RUN_TEST(test_save_reports_failed_writes);
    RUN_TEST(test_save_after_load_writes_only_the_changed_field);
    RUN_TEST(test_saving_the_same_value_twice_writes_once);
    RUN_TEST(test_a_value_changed_back_is_written_again);
    RUN_TEST(test_save_before_any_load_writes_every_field);
    RUN_TEST(test_a_failed_write_is_tried_again_by_the_next_save);
    RUN_TEST(test_a_failed_first_save_without_load_is_retried_in_full);
    RUN_TEST(test_the_schema_marker_is_written_when_a_migration_could_not_record_it);
    return UNITY_END();
}
