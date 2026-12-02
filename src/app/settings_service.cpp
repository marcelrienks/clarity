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
#ifdef CLARITY_TEST_SEED_INVALID_PANEL
    // Test only: store a removed panel name as the default panel (D-07)
    store_.PutString(clarity::core::settings_keys::SYSTEM, clarity::core::settings_keys::DEFAULT_PANEL,
                     "DiagnosticPanel");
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
    if (report.writeFailed)
    {
        log_w("Settings: a write failed, it is retried on the next boot");
    }
    log_i("Settings %s: brightness=%u debounce=%ums pressure=%u/%ums temperature=%u/%ums", what,
          static_cast<unsigned>(settings_.brightnessPct), static_cast<unsigned>(settings_.debounceMs),
          static_cast<unsigned>(settings_.pressure.deadbandPct), static_cast<unsigned>(settings_.pressure.sampleMs),
          static_cast<unsigned>(settings_.temperature.deadbandPct),
          static_cast<unsigned>(settings_.temperature.sampleMs));
}

} // namespace clarity
