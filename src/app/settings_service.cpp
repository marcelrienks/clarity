#include "app/settings_service.h"

#include "utilities/error_report.h"
#include "utilities/logging.h"

namespace clarity
{

void SettingsService::Begin()
{
    const clarity::hal::NvsInitResult nvs = clarity::hal::NvsStore::Begin();
    if (nvs.erased)
    {
        clarity::ReportError(errors_, clarity::core::ErrorLevel::Warning, "Settings",
                             "Storage was erased - settings reset to defaults");
    }
    // Q-20: init (or the recovery erase) failed, so the device runs on defaults and cannot save. Say so now, not at the
    // first failed save
    if (nvs.error != ESP_OK)
    {
        clarity::ReportError(errors_, clarity::core::ErrorLevel::Warning, clarity::core::Fault::NvsUnavailable,
                             "Settings", "Storage unavailable - using default settings, changes are not saved");
    }
#ifdef CLARITY_TEST_SEED_INVALID_SETTING
    // Test only: store a long press time that is not on the option list. Not the brightness: the first-boot
    // migration drops that key, so the seed would be gone before the load
    store_.PutInt32(clarity::core::settings_keys::BUTTON, clarity::core::settings_keys::LONG_PRESS, 1234);
#endif
    LoadAndReport("loaded");
    revision_ = 1;
}

bool SettingsService::Update(const clarity::core::Settings &settings)
{
    if (settings == settings_)
    {
        return true;
    }
    settings_ = settings;
    ++revision_;
    if (!settings_store_.Save(settings_))
    {
        clarity::ReportError(errors_, clarity::core::ErrorLevel::Warning, clarity::core::Fault::NvsWriteFailed,
                             "Settings", "Saving settings failed - changes are lost on reboot");
        return false;
    }
    return true;
}

void SettingsService::LoadAndReport([[maybe_unused]] const char *what)
{
    clarity::core::SettingsLoadReport report;
    settings_ = settings_store_.Load(&report);
    if (report.migrated)
    {
        log_i("Settings: migration 1 applied");
    }
    if (report.rewritten > 0)
    {
        log_w("Settings: %u invalid stored value(s) replaced by defaults", static_cast<unsigned>(report.rewritten));
        log_t(test_events::INVALID_STORED_SETTING_REPLACED_BY_DEFAULT);
    }
    if (report.write_failed)
    {
        log_w("Settings: a write failed, it is retried on the next boot");
    }
    log_i("Settings %s: brightness=%u debounce=%ums pressure=%u/%ums temperature=%u/%ums", what,
          static_cast<unsigned>(settings_.brightness_pct), static_cast<unsigned>(settings_.debounce_ms),
          static_cast<unsigned>(settings_.pressure.deadband_pct), static_cast<unsigned>(settings_.pressure.sample_ms),
          static_cast<unsigned>(settings_.temperature.deadband_pct),
          static_cast<unsigned>(settings_.temperature.sample_ms));
}

} // namespace clarity
