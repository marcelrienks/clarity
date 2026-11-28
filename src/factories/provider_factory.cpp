#include "factories/provider_factory.h"
#include "managers/error_manager.h"
#include "hal/display_driver.h"
#include <Arduino.h>

#include "esp32-hal-log.h"

// ========== Public Interface Methods ==========

/**
 * @brief Creates the display driver and initialises the panel, LVGL and the draw buffers
 * @return Unique pointer to DisplayDriver or nullptr on failure
 */
std::unique_ptr<DisplayDriver> ProviderFactory::CreateDisplayDriver()
{
    auto driver = std::make_unique<DisplayDriver>();
    if (!driver->Begin())
    {
        log_e("ProviderFactory: DisplayDriver initialization failed");
        ErrorManager::Instance().ReportCriticalError("ProviderFactory", "DisplayDriver initialization failed");
        return nullptr;
    }

    return driver;
}
