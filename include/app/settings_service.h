#pragma once

#include <cstdint>

#include "clarity/core/error_log.h"
#include "clarity/core/settings.h"
#include "clarity/core/settings_store.h"
#include "hal/nvs_store.h"

namespace clarity
{

/**
 * @class SettingsService
 * @brief Owns the typed Settings: loads them from NVS and hands them out by value (A-07, D-05)
 *
 * @details Begin() initialises NVS (H-05), runs the settings migration and loads. Consumers take a copy of
 * Get() and compare Revision() to notice a change; nothing calls back. The Config panel edits the Settings
 * through Update(), which saves them and bumps the revision.
 */
class SettingsService
{
  public:
    explicit SettingsService(clarity::core::ErrorLog &errors) noexcept
        : errors_(errors), store_(), settings_store_(store_)
    {
    }

    /// Initialises NVS and loads the settings, running the migration. Call once at startup
    void Begin();

    /// Replaces the settings and saves them to NVS. Bumps Revision() only when something changed. Returns false
    /// (the new values stay in effect until reboot) when a write failed; an error is reported
    bool Update(const clarity::core::Settings &settings);

    const clarity::core::Settings &Get() const noexcept
    {
        return settings_;
    }

    /// Starts at 1 after Begin() and grows by one for every Update() that changed a value
    uint32_t Revision() const noexcept
    {
        return revision_;
    }

  private:
    void LoadAndReport(const char *what);

    clarity::core::ErrorLog &errors_;
    clarity::hal::NvsStore store_;
    clarity::core::SettingsStore settings_store_;
    clarity::core::Settings settings_{};
    uint32_t revision_ = 0;
};

} // namespace clarity
