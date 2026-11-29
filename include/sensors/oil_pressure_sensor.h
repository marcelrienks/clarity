#pragma once

// System/Library Includes
#include <string>
#include <vector>

// Project Includes
#include "clarity/core/error_log.h"
#include "definitions/constants.h"
#include "hal/board.h"
#include "hal/board_io.h"
#include "sensors/reading.h"

/**
 * @class OilPressureSensor
 * @brief Oil pressure monitoring sensor with unit-aware conversions
 *
 * @details This sensor monitors engine oil pressure levels and provides
 * readings in the unit requested by the consuming panel/component.
 * It samples the ADC at a configurable interval and keeps the last converted reading.
 *
 * @model_role Provides oil pressure data to OemOilPressureComponent
 * @supported_units: Bar, PSI, kPa
 * @range 0-10 Bar (0-145 PSI, 0-1000 kPa) typical automotive range
 * @display_scale Component expects 0-60 scale representing 0.0-6.0 Bar
 *               Sensor readings are mapped: actual_bar * 10 = display_value
 *               Example: 2.5 Bar reading becomes value 25 for display
 * @update_frequency Configurable via constructor
 *
 * @unit_conversion:
 * - Bar: Direct mapping 0-10 Bar
 * - PSI: 0-145 PSI (14.5 PSI per Bar)
 * - kPa: 0-1000 kPa (100 kPa per Bar)
 *
 * @hardware_interface 3.3V analog pressure sensor input via GPIO pin
 * @calibration 22k potentiometer: 0V = 0 Bar, 3.3V = 10 Bar
 *
 * @context This sensor provides pressure readings in the unit requested
 * by the panel, removing unit conversion logic from display components.
 */
class OilPressureSensor
{
  public:
    // ========== Constructors and Destructor ==========
    OilPressureSensor(clarity::hal::BoardIo *board_io_in, clarity::core::ErrorLog &errors, int update_rate_ms = 500);

    // ========== Public Interface Methods ==========
    void Init();
    Reading GetReading();

    // Unit support
    void SetTargetUnit(const std::string &unit);
    std::vector<std::string> GetSupportedUnits() const;

    void SetUpdateRate(int update_rate_ms);
    void SetCalibration(float offset, float scale);

  protected:
    // ========== Protected Methods ==========
    int32_t ReadRawValue();
    int32_t ConvertReading(int32_t raw_value);

  private:
    // ========== Private Constants ==========
    static constexpr int32_t ADC_MAX_VALUE = 4095; ///< 12-bit ADC

    // ========== Private Data Members ==========
    clarity::hal::BoardIo *board_io_;
    clarity::core::ErrorLog &errors_;
    float calibration_offset_ = 0.0f;
    float calibration_scale_ = 1.0f;
    std::string target_unit_ = "Bar";
    int32_t current_reading_ = 0;
    unsigned long last_update_time_ = 0;
    unsigned long update_interval_ms_;
};