#pragma once

#include <cstddef>

#include "clarity/core/settings.h"

namespace clarity::core
{
/// One row of a section menu: a setting with a fixed list of choices (Q-14).
/// Choices are addressed by index into the typed list in `setting_options`, so a value outside the list
/// (for example `PanelId::Error` as the default panel) cannot be offered or stored.
struct SettingField
{
    const char *label;
    size_t option_count;
    const char *const *option_labels; ///< `option_count` display strings, same order as the option list
    bool toggle;                      ///< true/false setting: the panel flips it instead of opening a list
    size_t (*get)(const Settings &);  ///< index of the current value, or `option_count` if it is not in the list
    bool (*set)(Settings &, size_t);  ///< false (and no change) when the index is out of range
};

struct SettingSection
{
    const char *title;
    const SettingField *fields;
    size_t field_count;
};

namespace settings_menu_detail
{
template <typename T, size_t N> constexpr size_t IndexOf(T value, const T (&list)[N]) noexcept
{
    for (size_t i = 0; i < N; ++i)
    {
        if (list[i] == value)
        {
            return i;
        }
    }
    return N;
}

template <size_t N> constexpr size_t IndexOf(float value, const float (&list)[N]) noexcept
{
    for (size_t i = 0; i < N; ++i)
    {
        const float d = value - list[i];
        if ((d < 0.0f ? -d : d) < 1e-4f)
        {
            return i;
        }
    }
    return N;
}

inline constexpr const char *PANEL_LABELS[] = {"Oil", "Config"};
inline constexpr const char *PRESSURE_UNIT_LABELS[] = {"Bar", "PSI", "kPa"};
inline constexpr const char *TEMPERATURE_UNIT_LABELS[] = {"C", "F"};
inline constexpr const char *SAMPLE_LABELS[] = {"250", "500", "1000", "2000"};
inline constexpr const char *OFFSET_LABELS[] = {"-5.0", "-2.0", "-1.0", "-0.5", "0.0", "0.5", "1.0", "2.0", "5.0"};
inline constexpr const char *SCALE_LABELS[] = {"0.90", "0.95", "1.00", "1.05", "1.10"};
inline constexpr const char *DEADBAND_LABELS[] = {"1", "3", "5"};
inline constexpr const char *BRIGHTNESS_LABELS[] = {"0%",  "10%", "20%", "30%", "40%", "50%",
                                                    "60%", "70%", "80%", "90%", "100%"};
inline constexpr const char *DEBOUNCE_LABELS[] = {"20", "50", "100"};
inline constexpr const char *LONG_PRESS_LABELS[] = {"1000", "1500", "2000", "3000"};
inline constexpr const char *SPLASH_LABELS[] = {"1500ms", "1750ms", "2000ms", "2500ms"};
inline constexpr const char *BOOL_LABELS[] = {"true", "false"}; // index 0 = true

namespace so = setting_options;

/// Binds one `Settings` member to its option list. `Ref` returns the member, `List` the allowed values.
template <typename Binding> struct Field
{
    static size_t Get(const Settings &s) noexcept
    {
        const auto &list = Binding::List();
        return IndexOf(Binding::Ref(const_cast<Settings &>(s)), list);
    }

    static bool Set(Settings &s, size_t i) noexcept
    {
        const auto &list = Binding::List();
        if (i >= sizeof(list) / sizeof(list[0]))
        {
            return false;
        }
        Binding::Ref(s) = list[i];
        return true;
    }

    template <size_t N>
    static constexpr SettingField Make(const char *label, const char *const (&labels)[N], bool toggle = false) noexcept
    {
        return SettingField{label, N, labels, toggle, &Get, &Set};
    }
};

#define CLARITY_BINDING(NAME, REF, LIST)                                                                               \
    struct NAME                                                                                                        \
    {                                                                                                                  \
        static constexpr auto &Ref(Settings &s) noexcept                                                               \
        {                                                                                                              \
            return s.REF;                                                                                              \
        }                                                                                                              \
        static constexpr const auto &List() noexcept                                                                   \
        {                                                                                                              \
            return so::LIST;                                                                                           \
        }                                                                                                              \
    }

CLARITY_BINDING(DebounceB, debounce_ms, DEBOUNCE_MS);
CLARITY_BINDING(LongPressB, long_press_ms, LONG_PRESS_MS);
CLARITY_BINDING(BrightnessB, brightness_pct, BRIGHTNESS_PCT);
CLARITY_BINDING(PressUnitB, pressure.unit, PRESSURE_UNITS);
CLARITY_BINDING(PressRateB, pressure.sample_ms, SAMPLE_MS);
CLARITY_BINDING(PressOffsetB, pressure.offset, OFFSETS);
CLARITY_BINDING(PressScaleB, pressure.scale, SCALES);
CLARITY_BINDING(PressDeadbandB, pressure.deadband_pct, DEADBAND_PCT);
CLARITY_BINDING(TempUnitB, temperature.unit, TEMPERATURE_UNITS);
CLARITY_BINDING(TempRateB, temperature.sample_ms, SAMPLE_MS);
CLARITY_BINDING(TempOffsetB, temperature.offset, OFFSETS);
CLARITY_BINDING(TempScaleB, temperature.scale, SCALES);
CLARITY_BINDING(TempDeadbandB, temperature.deadband_pct, DEADBAND_PCT);
CLARITY_BINDING(SplashMsB, splash_ms, SPLASH_MS);
CLARITY_BINDING(DefaultPanelB, default_panel, DEFAULT_PANELS);
#undef CLARITY_BINDING

/// Show Splash is a bool: index 0 = true, 1 = false
struct ShowSplashB
{
    static size_t Get(const Settings &s) noexcept
    {
        return s.show_splash ? 0 : 1;
    }
    static bool Set(Settings &s, size_t i) noexcept
    {
        if (i > 1)
        {
            return false;
        }
        s.show_splash = (i == 0);
        return true;
    }
};

inline constexpr SettingField BUTTON_FIELDS[] = {
    Field<DebounceB>::Make("Debounce (ms)", DEBOUNCE_LABELS),
    Field<LongPressB>::Make("Long Press (ms)", LONG_PRESS_LABELS),
};
inline constexpr SettingField DISPLAY_FIELDS[] = {
    Field<BrightnessB>::Make("Brightness", BRIGHTNESS_LABELS),
};
inline constexpr SettingField OIL_PRESSURE_FIELDS[] = {
    Field<PressUnitB>::Make("Pressure Unit", PRESSURE_UNIT_LABELS),
    Field<PressRateB>::Make("Update Rate (ms)", SAMPLE_LABELS),
    Field<PressOffsetB>::Make("Calibration Offset", OFFSET_LABELS),
    Field<PressScaleB>::Make("Calibration Scale", SCALE_LABELS),
    Field<PressDeadbandB>::Make("Dead-band (%)", DEADBAND_LABELS),
};
inline constexpr SettingField OIL_TEMPERATURE_FIELDS[] = {
    Field<TempUnitB>::Make("Temperature Unit", TEMPERATURE_UNIT_LABELS),
    Field<TempRateB>::Make("Update Rate (ms)", SAMPLE_LABELS),
    Field<TempOffsetB>::Make("Calibration Offset", OFFSET_LABELS),
    Field<TempScaleB>::Make("Calibration Scale", SCALE_LABELS),
    Field<TempDeadbandB>::Make("Dead-band (%)", DEADBAND_LABELS),
};
inline constexpr SettingField SPLASH_FIELDS[] = {
    Field<SplashMsB>::Make("Duration", SPLASH_LABELS),
};
inline constexpr SettingField SYSTEM_FIELDS[] = {
    Field<DefaultPanelB>::Make("Default Panel", PANEL_LABELS),
    SettingField{"Show Splash", 2, BOOL_LABELS, true, &ShowSplashB::Get, &ShowSplashB::Set},
};
} // namespace settings_menu_detail

#define CLARITY_SECTION(TITLE, ARR)                                                                                    \
    SettingSection                                                                                                     \
    {                                                                                                                  \
        TITLE, settings_menu_detail::ARR, sizeof(settings_menu_detail::ARR) / sizeof(settings_menu_detail::ARR[0])     \
    }

/// The Config menu (Q-14). Sections are sorted by title, as today. There is no `system.update_rate` (Q-16) and
/// no way to choose `DiagnosticPanel`. Section titles are the existing display names (constants.h).
inline constexpr SettingSection SETTINGS_MENU[] = {
    CLARITY_SECTION("Button", BUTTON_FIELDS),           CLARITY_SECTION("Display", DISPLAY_FIELDS),
    CLARITY_SECTION("Oil Press.", OIL_PRESSURE_FIELDS), CLARITY_SECTION("Oil Temp.", OIL_TEMPERATURE_FIELDS),
    CLARITY_SECTION("Splash Scr.", SPLASH_FIELDS),      CLARITY_SECTION("System", SYSTEM_FIELDS),
};
inline constexpr size_t SETTINGS_MENU_SECTIONS = sizeof(SETTINGS_MENU) / sizeof(SETTINGS_MENU[0]);
#undef CLARITY_SECTION
} // namespace clarity::core
