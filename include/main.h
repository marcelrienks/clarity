#pragma once

/**
 * @file main.h
 * @brief Main application entry point and core system includes
 *
 * @details This header defines the main application version and includes all core
 * system dependencies. It serves as the central coordination point for the
 * Clarity ESP32 digital gauge system.
 * @architecture MVP (Model-View-Presenter) with layered design
 * @target_hardware ESP32-WROOM-32 with 1.28" round GC9A01 display
 *
 * @system_flow:
 * 1. Device initialization and display setup
 * 2. Preference loading and theme configuration
 * 3. Panel manager initialization and default panel loading
 * 4. Main event loop with a single LVGL pump that paces the loop
 *
 * @context This is the main entry point for the application. The system
 * follows a strict initialization order and uses dependency injection for
 * coordinating system services.
 */

// ========== Macros/Defines ==========
#define UI_VERSION "4.1.0"

// ========== System/Library Includes ==========
// Third-party header: keep project warning flags from firing inside it
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wnon-virtual-dtor"
#pragma GCC diagnostic ignored "-Woverloaded-virtual"
#include <LovyanGFX.hpp>
#pragma GCC diagnostic pop
#include <lvgl.h>

// ========== Project Includes ==========
#include "definitions/constants.h"
#include <memory>

// ========== Forward Declarations ==========
class ProviderFactory;
class ManagerFactory;
class DeviceProvider;
class IGpioProvider;
class Theme;
class ScreenManager;
class Inputs;
class ErrorManager;

// ========== Global Variables ==========
// Global factories - dual factory pattern implementation
extern std::unique_ptr<ProviderFactory> provider_factory;
extern std::unique_ptr<ManagerFactory> manager_factory;

// Global providers - created by ProviderFactory
extern std::unique_ptr<DeviceProvider> device_provider;
extern std::unique_ptr<IGpioProvider> gpio_provider;

// Global managers - created by ManagerFactory
extern std::unique_ptr<Theme> ui_theme;
extern std::unique_ptr<ScreenManager> screen_manager;
extern std::unique_ptr<Inputs> inputs;
extern ErrorManager *error_manager;
