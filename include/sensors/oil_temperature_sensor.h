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
 * @class OilTemperatureSensor
 * @brief Oil temperature monitoring sensor with unit-aware conversions
 *
 * @details This sensor monitors engine oil temperature levels and provides
 * readings in the unit requested by the consuming panel/component.
 * It samples the ADC at a configurable interval and keeps the last converted reading.
 *
 * @model_role Provides oil temperature data to OemOilTemperatureComponent
 * @supported_units: C (Celsius), F (Fahrenheit)
 * @range 0-120°C (32-248°F) typical automotive range
 * @update_frequency Configurable via constructor
 *
 * @unit_conversion:
 * - C: Direct mapping 0-120°C
 * - F: 32-248°F (C * 9/5 + 32)
 *
 * @hardware_interface 3.3V analog temperature sensor input via GPIO pin
 * @calibration 22k potentiometer: 0V = 0°C, 3.3V = 120°C
 *
 * @context This sensor provides temperature readings in the unit requested
 * by the panel, removing unit conversion logic from display components.
 */
class OilTemperatureSensor
{
  public:
    // ========== Constructors and Destructor ==========
    OilTemperatureSensor(clarity::hal::BoardIo *board_io_in, clarity::core::ErrorLog &errors, int update_rate_ms = 500);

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
    std::string target_unit_ = "C";
    int32_t current_reading_ = 0;
    unsigned long last_update_time_ = 0;
    unsigned long update_interval_ms_;
};