#pragma once

#include <cstdint>

#include "clarity/core/settings.h"
#include "clarity/core/settings_store.h"
#include "hal/nvs_store.h"

/**
 * @class SettingsService
 * @brief Owns the typed Settings: loads them from NVS and hands them out by value (A-07, D-05)
 *
 * @details Begin() initialises NVS (H-05), runs the settings migration and loads. Consumers take a copy of
 * Get() and compare Revision() to notice a change; nothing calls back. Until ConfigPanel edits the Settings
 * directly (6.6) the Config menu still writes NVS through the old ConfigurationManager, so the loop calls
 * Reload() when Config is left and the new values reach their consumers through the revision.
 */
class SettingsService
{
  public:
    SettingsService() noexcept : store_(), settings_store_(store_)
    {
    }

    /// Initialises NVS and loads the settings. Call once, before the old ConfigurationManager reads NVS, so the
    /// migration has run when it does
    void Begin();

    /// Reads the settings from NVS again. Bumps Revision() only when something changed
    void Reload();

    const clarity::core::Settings &Get() const noexcept
    {
        return settings_;
    }

    /// Starts at 1 after Begin() and grows by one for every Reload() that changed a value
    uint32_t Revision() const noexcept
    {
        return revision_;
    }

  private:
    void LoadAndReport(const char *what);

    clarity::hal::NvsStore store_;
    clarity::core::SettingsStore settings_store_;
    clarity::core::Settings settings_{};
    uint32_t revision_ = 0;
};
