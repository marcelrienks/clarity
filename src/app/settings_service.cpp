#include "app/settings_service.h"

#include "managers/error_manager.h"
#include "utilities/logging.h"

void SettingsService::Begin()
{
    const clarity::hal::NvsInitResult nvs = clarity::hal::NvsStore::Begin();
    if (nvs.erased)
    {
        ErrorManager::Instance().ReportWarning("Settings", "Storage was erased - settings reset to defaults");
    }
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
        ErrorManager::Instance().ReportWarning("Settings", "Saving settings failed - changes are lost on reboot");
        return false;
    }
    return true;
}

void SettingsService::LoadAndReport(const char *what)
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
