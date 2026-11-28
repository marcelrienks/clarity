#include "factories/provider_factory.h"
#include "managers/error_manager.h"
#include "hal/display_driver.h"
#include "providers/gpio_provider.h"
#include <Arduino.h>

#include "esp32-hal-log.h"

// ========== Public Interface Methods ==========

/**
 * @brief Creates a GPIO provider for hardware pin control
 * @return Unique pointer to IGpioProvider interface or nullptr on failure
 *
 * Instantiates GpioProvider with exception handling for allocation failures.
 * Provides hardware abstraction for GPIO operations including digital/analog
 * reads and interrupt management.
 */
std::unique_ptr<IGpioProvider> ProviderFactory::CreateGpioProvider()
{
    auto provider = std::make_unique<GpioProvider>();
    if (!provider)
    {
        log_e("Failed to create GpioProvider - allocation failed");
        ErrorManager::Instance().ReportCriticalError("ProviderFactory",
                                                     "GpioProvider allocation failed - out of memory");
        return nullptr;
    }
    return provider;
}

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
