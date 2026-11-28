#pragma once

#include "interfaces/i_gpio_provider.h"
#include <Arduino.h>
#include <memory>

// Forward declarations
class ErrorManager;
class ProviderFactory;

/**
 * @class ManagerFactory
 * @brief Concrete factory for creating manager instances with error handling and logging
 *
 * @details This factory implements IManagerFactory interface and provides methods
 * for creating all manager types used in the Clarity system. It uses IProviderFactory
 * to obtain hardware providers, implementing the dual factory pattern for clear
 * separation of concerns. Each factory method includes proper error handling,
 * null checking, dependency validation, and debug logging for initialization tracking.
 *
 * @design_pattern Dual Factory Pattern (Concrete Factory using Abstract Provider Factory)
 * @error_handling All methods return nullptr on failure with error logging
 * @logging Debug level logging for successful creations, error level for failures
 * @dependency_validation All required dependencies are validated before construction
 * @testability Implements IManagerFactory interface and accepts IProviderFactory for test injection
 */
class ManagerFactory
{
  public:
    // ========== Constructors and Destructor ==========
    explicit ManagerFactory(std::unique_ptr<ProviderFactory> provider_factory);
    ManagerFactory();
    ~ManagerFactory() = default;

    // ========== Public Interface Methods ==========
    // Factory methods
    ErrorManager *CreateErrorManager();

  private:
    // ========== Static Methods ==========
    static ErrorManager *CreateErrorManagerImpl();

    // ========== Private Data Members ==========
    std::unique_ptr<ProviderFactory> provider_factory_;
};