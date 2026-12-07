#pragma once

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "clarity/core/key_value_store.h"
#include "clarity/core/settings.h"

namespace clarity::core
{
/// NVS layout of the settings. Existing devices hold values under these exact
/// namespaces, keys and types, so they must not change.
namespace settings_keys
{
inline constexpr const char *SYSTEM = "cfg_system";
inline constexpr const char *PRESSURE = "cfg_oil_pressur";
inline constexpr const char *TEMPERATURE = "cfg_oil_tempera";
inline constexpr const char *BUTTON = "cfg_button_sens";
inline constexpr const char *SPLASH = "cfg_splash_pane";
/// Brightness only. The name is kept so stored values still load.
inline constexpr const char *STYLE = "cfg_style_manag";
inline constexpr const char *META = "cfg_meta";

inline constexpr const char *DEFAULT_PANEL = "default_panel"; ///< string
inline constexpr const char *UPDATE_RATE = "update_rate";     ///< int; system: removed (Q-16), sensors: sample rate
inline constexpr const char *SHOW_SPLASH = "show_splash";     ///< bool
inline constexpr const char *BRIGHTNESS = "brightness";       ///< int
inline constexpr const char *UNIT = "unit";                   ///< string
inline constexpr const char *OFFSET = "offset";               ///< float
inline constexpr const char *SCALE = "scale";                 ///< float
inline constexpr const char *DEADBAND =
    "deadband"; ///< int (short key: the old dotted key never fit the 15 character limit)
inline constexpr const char *DEBOUNCE = "debounce_ms";     ///< int
inline constexpr const char *LONG_PRESS = "long_press_ms"; ///< int
inline constexpr const char *DURATION = "duration";        ///< string, e.g. "1500"
inline constexpr const char *SCHEMA = "schema";            ///< int, in META

/// Stored panel names: the legacy class names
inline constexpr const char *PANEL_OIL = "OemOilPanel";
inline constexpr const char *PANEL_CONFIG = "ConfigPanel";

inline constexpr int32_t CURRENT_SCHEMA = 1;
} // namespace settings_keys

static_assert(FitsKeyLimit(settings_keys::SYSTEM) && FitsKeyLimit(settings_keys::PRESSURE) &&
                  FitsKeyLimit(settings_keys::TEMPERATURE) && FitsKeyLimit(settings_keys::BUTTON) &&
                  FitsKeyLimit(settings_keys::SPLASH) && FitsKeyLimit(settings_keys::STYLE) &&
                  FitsKeyLimit(settings_keys::META),
              "every settings namespace must fit the 15 character NVS limit");
static_assert(FitsKeyLimit(settings_keys::DEFAULT_PANEL) && FitsKeyLimit(settings_keys::UPDATE_RATE) &&
                  FitsKeyLimit(settings_keys::SHOW_SPLASH) && FitsKeyLimit(settings_keys::BRIGHTNESS) &&
                  FitsKeyLimit(settings_keys::UNIT) && FitsKeyLimit(settings_keys::OFFSET) &&
                  FitsKeyLimit(settings_keys::SCALE) && FitsKeyLimit(settings_keys::DEADBAND) &&
                  FitsKeyLimit(settings_keys::DEBOUNCE) && FitsKeyLimit(settings_keys::LONG_PRESS) &&
                  FitsKeyLimit(settings_keys::DURATION) && FitsKeyLimit(settings_keys::SCHEMA),
              "every settings key must fit the 15 character NVS limit");

/// What Load() did, so the caller can report it
struct SettingsLoadReport
{
    bool migrated = false;     ///< migration 1 ran
    uint8_t rewritten = 0;     ///< invalid stored values replaced by defaults
    bool write_failed = false; ///< a migration or rewrite write failed (retried on the next boot)
};

/// Loads and saves Settings through a KeyValueStore. No heap allocation, no callbacks.
class SettingsStore
{
  public:
    explicit SettingsStore(KeyValueStore &kv) noexcept : kv_(kv)
    {
    }

    /// Runs pending migrations, then reads every setting. A missing value keeps its default; an invalid
    /// one (out of range, not in the option list, unknown enum string) falls back to the default and is
    /// rewritten. Never fails: the worst case is all defaults.
    Settings Load(SettingsLoadReport *report = nullptr)
    {
        SettingsLoadReport r;
        Migrate(r);

        Settings s;
        using namespace settings_keys;

        // system
        {
            char buf[24];
            if (kv_.GetString(SYSTEM, DEFAULT_PANEL, buf, sizeof(buf)))
            {
                PanelId p = s.default_panel;
                if (ParsePanel(buf, p))
                {
                    s.default_panel = p;
                }
                else
                {
                    Rewrite(r, kv_.PutString(SYSTEM, DEFAULT_PANEL, PanelName(s.default_panel)));
                }
            }
        }
        LoadBool(SYSTEM, SHOW_SPLASH, s.show_splash);
        LoadChoice(STYLE, BRIGHTNESS, s.brightness_pct, setting_options::BRIGHTNESS_PCT, r);

        LoadSensor(PRESSURE, s.pressure, r);
        LoadSensor(TEMPERATURE, s.temperature, r);

        LoadChoice(BUTTON, DEBOUNCE, s.debounce_ms, setting_options::DEBOUNCE_MS, r);
        LoadChoice(BUTTON, LONG_PRESS, s.long_press_ms, setting_options::LONG_PRESS_MS, r);

        // splash: stored as a string
        {
            char buf[12];
            if (kv_.GetString(SPLASH, DURATION, buf, sizeof(buf)))
            {
                uint32_t ms = 0;
                if (ParseUint(buf, ms) && ms <= UINT16_MAX &&
                    IsOneOf(static_cast<uint16_t>(ms), setting_options::SPLASH_MS))
                {
                    s.splash_ms = static_cast<uint16_t>(ms);
                }
                else
                {
                    Rewrite(r, PutDuration(s.splash_ms));
                }
            }
        }

        if (report != nullptr)
        {
            *report = r;
        }
        saved_ = s;
        has_saved_ = true;
        return s;
    }

    /// Writes the settings that differ from what the store holds (what Load() returned or the last successful
    /// Save()), and the schema marker when it is not recorded yet. Before the first Load() every setting is
    /// written. A value whose write failed is written again by the next Save(). False when any write failed
    /// (the rest are still attempted).
    ///
    /// Writing only the changes saves flash wear and write time: the Config menu saves after every choice, and
    /// the NVS layer would otherwise be asked to rewrite all fields each time.
    bool Save(const Settings &s)
    {
        using namespace settings_keys;
        bool ok = true;
        ok &= SaveField(saved_.default_panel, s.default_panel,
                        [&] { return kv_.PutString(SYSTEM, DEFAULT_PANEL, PanelName(s.default_panel)); });
        ok &= SaveField(saved_.show_splash, s.show_splash,
                        [&] { return kv_.PutBool(SYSTEM, SHOW_SPLASH, s.show_splash); });
        ok &= SaveField(saved_.brightness_pct, s.brightness_pct,
                        [&] { return kv_.PutInt32(STYLE, BRIGHTNESS, s.brightness_pct); });
        ok &= SaveSensor(PRESSURE, saved_.pressure, s.pressure);
        ok &= SaveSensor(TEMPERATURE, saved_.temperature, s.temperature);
        ok &=
            SaveField(saved_.debounce_ms, s.debounce_ms, [&] { return kv_.PutInt32(BUTTON, DEBOUNCE, s.debounce_ms); });
        ok &= SaveField(saved_.long_press_ms, s.long_press_ms,
                        [&] { return kv_.PutInt32(BUTTON, LONG_PRESS, s.long_press_ms); });
        ok &= SaveField(saved_.splash_ms, s.splash_ms, [&] { return PutDuration(s.splash_ms); });
        // Saved values are in the current layout: record it, or the next Load would migrate (and drop) them
        if (!schema_recorded_)
        {
            if (kv_.PutInt32(META, SCHEMA, CURRENT_SCHEMA))
            {
                schema_recorded_ = true;
            }
            else
            {
                ok = false;
            }
        }
        // Without a Load() before, saved_ is only trusted once every field was written
        has_saved_ |= ok;
        return ok;
    }

  private:
    /// Migration 1 (Q-15, Q-16): the previously dead settings never took effect, so any stored value is
    /// dropped (they load as defaults); `system.update_rate` is removed. Brightness is reset because the
    /// old default 80 was never applied (the screen always ran at 100). The schema is recorded only when
    /// every write succeeded, so a failed migration runs again on the next boot.
    void Migrate(SettingsLoadReport &r)
    {
        using namespace settings_keys;
        int32_t schema = 0;
        if (kv_.GetInt32(META, SCHEMA, schema) && schema >= CURRENT_SCHEMA)
        {
            schema_recorded_ = true;
            return;
        }
        bool ok = true;
        for (const char *ns : {PRESSURE, TEMPERATURE})
        {
            ok &= Drop(ns, UPDATE_RATE);
            ok &= Drop(ns, OFFSET);
            ok &= Drop(ns, SCALE);
            ok &= Drop(ns, DEADBAND);
        }
        ok &= Drop(BUTTON, DEBOUNCE);
        ok &= Drop(STYLE, BRIGHTNESS);
        ok &= Drop(SYSTEM, UPDATE_RATE);
        if (ok)
        {
            ok = kv_.PutInt32(META, SCHEMA, CURRENT_SCHEMA);
        }
        schema_recorded_ = ok;
        r.migrated = ok;
        r.write_failed |= !ok;
    }

    /// Removes a key; a key that was never there counts as success
    bool Drop(const char *ns, const char *key)
    {
        int32_t i = 0;
        float f = 0.0F;
        char str[64];
        const bool present =
            kv_.GetInt32(ns, key, i) || kv_.GetFloat(ns, key, f) || kv_.GetString(ns, key, str, sizeof(str));
        return !present || kv_.Remove(ns, key);
    }

    static void Rewrite(SettingsLoadReport &r, bool ok)
    {
        ++r.rewritten;
        r.write_failed |= !ok;
    }

    void LoadBool(const char *ns, const char *key, bool &field)
    {
        bool v = false;
        if (kv_.GetBool(ns, key, v))
        {
            field = v;
        }
    }

    template <typename T, size_t N>
    void LoadChoice(const char *ns, const char *key, T &field, const T (&options)[N], SettingsLoadReport &r)
    {
        int32_t v = 0;
        if (!kv_.GetInt32(ns, key, v))
        {
            return;
        }
        if (v >= 0 && v <= INT32_C(65535) && IsOneOf(static_cast<T>(v), options))
        {
            field = static_cast<T>(v);
        }
        else
        {
            Rewrite(r, kv_.PutInt32(ns, key, field));
        }
    }

    template <size_t N>
    void LoadFloat(const char *ns, const char *key, float &field, const float (&options)[N], SettingsLoadReport &r)
    {
        float v = 0.0F;
        if (!kv_.GetFloat(ns, key, v))
        {
            return;
        }
        if (IsOneOf(v, options))
        {
            field = v;
        }
        else
        {
            Rewrite(r, kv_.PutFloat(ns, key, field));
        }
    }

    template <typename UnitT> void LoadSensor(const char *ns, SensorSettings<UnitT> &s, SettingsLoadReport &r)
    {
        using namespace settings_keys;
        char buf[8];
        if (kv_.GetString(ns, UNIT, buf, sizeof(buf)))
        {
            UnitT u;
            if (ParseUnit(buf, u))
            {
                s.unit = u;
            }
            else
            {
                Rewrite(r, kv_.PutString(ns, UNIT, UnitName(s.unit)));
            }
        }
        LoadChoice(ns, UPDATE_RATE, s.sample_ms, setting_options::SAMPLE_MS, r);
        LoadFloat(ns, OFFSET, s.offset, setting_options::OFFSETS, r);
        LoadFloat(ns, SCALE, s.scale, setting_options::SCALES, r);
        LoadChoice(ns, DEADBAND, s.deadband_pct, setting_options::DEADBAND_PCT, r);
    }

    /// Writes one field when it differs from what the store holds; the saved copy follows only a successful write,
    /// so a failed one is tried again by the next Save()
    template <typename T, typename PutFn> bool SaveField(T &saved, const T &value, PutFn put)
    {
        if (has_saved_ && saved == value)
        {
            return true;
        }
        if (!put())
        {
            return false;
        }
        saved = value;
        return true;
    }

    template <typename UnitT>
    bool SaveSensor(const char *ns, SensorSettings<UnitT> &saved, const SensorSettings<UnitT> &s)
    {
        using namespace settings_keys;
        bool ok = true;
        ok &= SaveField(saved.unit, s.unit, [&] { return kv_.PutString(ns, UNIT, UnitName(s.unit)); });
        ok &= SaveField(saved.sample_ms, s.sample_ms, [&] { return kv_.PutInt32(ns, UPDATE_RATE, s.sample_ms); });
        ok &= SaveField(saved.offset, s.offset, [&] { return kv_.PutFloat(ns, OFFSET, s.offset); });
        ok &= SaveField(saved.scale, s.scale, [&] { return kv_.PutFloat(ns, SCALE, s.scale); });
        ok &= SaveField(saved.deadband_pct, s.deadband_pct, [&] { return kv_.PutInt32(ns, DEADBAND, s.deadband_pct); });
        return ok;
    }

    bool PutDuration(uint16_t ms)
    {
        char buf[8];
        const auto res = std::to_chars(buf, buf + sizeof(buf) - 1, static_cast<unsigned>(ms));
        *res.ptr = '\0';
        return kv_.PutString(settings_keys::SPLASH, settings_keys::DURATION, buf);
    }

    /// Whole string must be a decimal number
    static bool ParseUint(const char *s, uint32_t &out) noexcept
    {
        const size_t n = std::strlen(s);
        if (n == 0)
        {
            return false;
        }
        const auto res = std::from_chars(s, s + n, out);
        return res.ec == std::errc() && res.ptr == s + n;
    }

    // ---- enum <-> stored string ----

    static const char *PanelName(PanelId p) noexcept
    {
        return p == PanelId::Config ? settings_keys::PANEL_CONFIG : settings_keys::PANEL_OIL;
    }

    /// Only the offered panels parse; the legacy DiagnosticPanel is rejected
    static bool ParsePanel(const char *s, PanelId &out) noexcept
    {
        if (std::strcmp(s, settings_keys::PANEL_OIL) == 0)
        {
            out = PanelId::Oil;
            return true;
        }
        if (std::strcmp(s, settings_keys::PANEL_CONFIG) == 0)
        {
            out = PanelId::Config;
            return true;
        }
        return false;
    }

    static const char *UnitName(PressureUnit u) noexcept
    {
        return u == PressureUnit::Psi ? "PSI" : u == PressureUnit::Kpa ? "kPa" : "Bar";
    }

    static const char *UnitName(TemperatureUnit u) noexcept
    {
        return u == TemperatureUnit::Fahrenheit ? "F" : "C";
    }

    static bool ParseUnit(const char *s, PressureUnit &out) noexcept
    {
        for (PressureUnit u : setting_options::PRESSURE_UNITS)
        {
            if (std::strcmp(s, UnitName(u)) == 0)
            {
                out = u;
                return true;
            }
        }
        return false;
    }

    static bool ParseUnit(const char *s, TemperatureUnit &out) noexcept
    {
        for (TemperatureUnit u : setting_options::TEMPERATURE_UNITS)
        {
            if (std::strcmp(s, UnitName(u)) == 0)
            {
                out = u;
                return true;
            }
        }
        return false;
    }

    KeyValueStore &kv_;
    Settings saved_{};             ///< What the store holds, per field; valid once has_saved_ is set
    bool has_saved_ = false;       ///< Load() or Save() has run, so saved_ is known
    bool schema_recorded_ = false; ///< The schema marker is in the store
};
} // namespace clarity::core
