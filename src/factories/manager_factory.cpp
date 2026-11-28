#include "factories/manager_factory.h"
#include "definitions/types.h"
#include "factories/provider_factory.h"
#include "managers/error_manager.h"
#include "providers/device_provider.h"
#include <esp32-hal-log.h>

// ========== Constructors and Destructor ==========

/**
 * @brief Constructs ManagerFactory with custom provider factory
 * @param providerFactory Provider factory for creating hardware providers
 *
 * Accepts ownership of a provider factory for dependency injection.
 * Falls back to creating default ProviderFactory if nullptr is provided.
 */
ManagerFactory::ManagerFactory(std::unique_ptr<ProviderFactory> provider_factory)
    : provider_factory_(std::move(provider_factory))
{
    if (!provider_factory_)
    {
        log_w("ManagerFactory created without provider factory - will create default ProviderFactory");
        provider_factory_ = std::make_unique<ProviderFactory>();
    }
}

/**
 * @brief Default constructor creates standard provider factory
 *
 * Initializes ManagerFactory with default ProviderFactory for
 * standard hardware provider creation.
 */
ManagerFactory::ManagerFactory() : provider_factory_(std::make_unique<ProviderFactory>())
{
}

/**
 * @brief Internal implementation for creating ErrorManager
 * @return Pointer to ErrorManager singleton or nullptr on failure
 *
 * Returns the singleton instance of ErrorManager for system-wide
 * error reporting and management.
 */
ErrorManager *ManagerFactory::CreateErrorManagerImpl()
{

    ErrorManager *error_manager = &ErrorManager::Instance();
    if (!error_manager)
    {
        log_e("ManagerFactory: Failed to get ErrorManager singleton instance");
        return nullptr;
    }

    return error_manager;
}

/**
 * @brief Creates ErrorManager singleton instance
 * @return Pointer to ErrorManager singleton
 *
 * Public interface method that delegates to implementation.
 */
ErrorManager *ManagerFactory::CreateErrorManager()
{
    return CreateErrorManagerImpl();
}
