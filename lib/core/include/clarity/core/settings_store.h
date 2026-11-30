#pragma once

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "clarity/core/key_value_store.h"
#include "clarity/core/settings.h"

namespace clarity::core
{
/// NVS layout of the settings (restructure.md 2.5). Existing devices hold values under these exact
/// namespaces, keys and types, so they must not change.
namespace settings_keys
{
inline constexpr const char *SYSTEM = "cfg_system";
inline constexpr const char *PRESSURE = "cfg_oil_pressur";
inline constexpr const char *TEMPERATURE = "cfg_oil_tempera";
inline constexpr const char *BUTTON = "cfg_button_sens";
inline constexpr const char *SPLASH = "cfg_splash_pane";
inline constexpr const char *STYLE = "cfg_style_manag"; ///< the old style_manager section: brightness only
inline constexpr const char *META = "cfg_meta";

inline constexpr const char *DEFAULT_PANEL = "default_panel"; ///< string
inline constexpr const char *UPDATE_RATE = "update_rate";     ///< int; system: removed (Q-16), sensors: sample rate
inline constexpr const char *SHOW_SPLASH = "show_splash";     ///< bool
inline constexpr const char *BRIGHTNESS = "brightness";       ///< int
inline constexpr const char *UNIT = "unit";                   ///< string
inline constexpr const char *OFFSET = "offset";               ///< float
inline constexpr const char *SCALE = "scale";                 ///< float
inline constexpr const char *DEADBAND = "deadband";           ///< int (D-05e: short key, the old dotted key never fit)
inline constexpr const char *DEBOUNCE = "debounce_ms";        ///< int
inline constexpr const char *LONG_PRESS = "long_press_ms";    ///< int
inline constexpr const char *DURATION = "duration";           ///< string, e.g. "1500"
inline constexpr const char *SCHEMA = "schema";               ///< int, in META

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
    bool migrated = false;    ///< migration 1 ran
    uint8_t rewritten = 0;    ///< invalid stored values replaced by defaults
    bool writeFailed = false; ///< a migration or rewrite write failed (retried on the next boot)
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
                PanelId p = s.defaultPanel;
                if (ParsePanel(buf, p))
                {
                    s.defaultPanel = p;
                }
                else
                {
                    Rewrite(r, kv_.PutString(SYSTEM, DEFAULT_PANEL, PanelName(s.defaultPanel)));
                }
            }
        }
        LoadBool(SYSTEM, SHOW_SPLASH, s.showSplash);
        LoadChoice(STYLE, BRIGHTNESS, s.brightnessPct, setting_options::BRIGHTNESS_PCT, r);

        LoadSensor(PRESSURE, s.pressure, r);
        LoadSensor(TEMPERATURE, s.temperature, r);

        LoadChoice(BUTTON, DEBOUNCE, s.debounceMs, setting_options::DEBOUNCE_MS, r);
        LoadChoice(BUTTON, LONG_PRESS, s.longPressMs, setting_options::LONG_PRESS_MS, r);

        // splash: stored as a string
        {
            char buf[12];
            if (kv_.GetString(SPLASH, DURATION, buf, sizeof(buf)))
            {
                uint32_t ms = 0;
                if (ParseUint(buf, ms) && ms <= UINT16_MAX &&
                    IsOneOf(static_cast<uint16_t>(ms), setting_options::SPLASH_MS))
                {
                    s.splashMs = static_cast<uint16_t>(ms);
                }
                else
                {
                    Rewrite(r, PutDuration(s.splashMs));
                }
            }
        }

        if (report != nullptr)
        {
            *report = r;
        }
        return s;
    }

    /// Writes every setting and the schema marker. False when any write failed (the rest are still attempted).
    bool Save(const Settings &s)
    {
        using namespace settings_keys;
        bool ok = true;
        ok &= kv_.PutString(SYSTEM, DEFAULT_PANEL, PanelName(s.defaultPanel));
        ok &= kv_.PutBool(SYSTEM, SHOW_SPLASH, s.showSplash);
        ok &= kv_.PutInt32(STYLE, BRIGHTNESS, s.brightnessPct);
        ok &= SaveSensor(PRESSURE, s.pressure);
        ok &= SaveSensor(TEMPERATURE, s.temperature);
        ok &= kv_.PutInt32(BUTTON, DEBOUNCE, s.debounceMs);
        ok &= kv_.PutInt32(BUTTON, LONG_PRESS, s.longPressMs);
        ok &= PutDuration(s.splashMs);
        // Saved values are in the current layout: record it, or the next Load would migrate (and drop) them
        ok &= kv_.PutInt32(META, SCHEMA, CURRENT_SCHEMA);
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
        r.migrated = ok;
        r.writeFailed |= !ok;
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
        r.writeFailed |= !ok;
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
        LoadChoice(ns, UPDATE_RATE, s.sampleMs, setting_options::SAMPLE_MS, r);
        LoadFloat(ns, OFFSET, s.offset, setting_options::OFFSETS, r);
        LoadFloat(ns, SCALE, s.scale, setting_options::SCALES, r);
        LoadChoice(ns, DEADBAND, s.deadbandPct, setting_options::DEADBAND_PCT, r);
    }

    template <typename UnitT> bool SaveSensor(const char *ns, const SensorSettings<UnitT> &s)
    {
        using namespace settings_keys;
        bool ok = true;
        ok &= kv_.PutString(ns, UNIT, UnitName(s.unit));
        ok &= kv_.PutInt32(ns, UPDATE_RATE, s.sampleMs);
        ok &= kv_.PutFloat(ns, OFFSET, s.offset);
        ok &= kv_.PutFloat(ns, SCALE, s.scale);
        ok &= kv_.PutInt32(ns, DEADBAND, s.deadbandPct);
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

    /// Only the offered panels parse; the legacy DiagnosticPanel is rejected (D-07)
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
};
} // namespace clarity::core
