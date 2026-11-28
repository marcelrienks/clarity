#pragma once

#include <cstdint>

#include <driver/spi_common.h>

/// Single source of truth for the board: pins, SPI bus and display geometry (A-06, D-16).
/// Target: NodeMCU-32S (ESP32-WROOM-32) with a 1.28" round GC9A01 240x240 display.
///
/// Everything is `constexpr` in a namespace, so nothing here can collide with Arduino names such as
/// `SPI`, `MOSI` or `CS` the way the old `device_provider.h` macros could.
///
/// GPIO 36 and 39 are input only and have no pull-up or pull-down. All analog reads use the 12-bit
/// ADC range (0 to 4095).
namespace clarity::hal::board
{
// ========== Analog inputs (ADC) ==========
constexpr int PIN_OIL_PRESSURE = 36;    ///< oil pressure sender
constexpr int PIN_OIL_TEMPERATURE = 39; ///< oil temperature sender

// ========== Digital inputs ==========
constexpr int PIN_KEY_PRESENT = 25;     ///< key present
constexpr int PIN_KEY_NOT_PRESENT = 26; ///< key not present
constexpr int PIN_LOCK = 27;            ///< lock state
constexpr int PIN_LIGHTS = 33;          ///< vehicle lights
constexpr int PIN_INPUT_BUTTON = 32;    ///< the single navigation button
constexpr int PIN_DEBUG_ERROR = 34;     ///< debug error trigger (development only)

// ========== ADC ==========
constexpr int ADC_RESOLUTION_BITS = 12; ///< 0 to 4095
constexpr int ADC_ATTENUATION_DB = 3;   ///< Arduino ADC_11db (enum value 3), about 0 to 3.3 V full scale

// ========== Display geometry ==========
constexpr int SCREEN_WIDTH = 240;
constexpr int SCREEN_HEIGHT = 240;
constexpr int SCREEN_OFFSET_X = 0;
constexpr int SCREEN_OFFSET_Y = 0;
constexpr bool SCREEN_RGB_ORDER = false;
constexpr int BYTES_PER_PIXEL = 2; ///< RGB565

/// Backlight PWM value (0 to 255) that the brightness setting calls 100 %. It is the level the device has
/// always run at (restructure.md Q-15), so wiring the setting changes nothing on a default device.
constexpr int BACKLIGHT_FULL_PWM = 100;

// ========== Display SPI bus ==========
constexpr spi_host_device_t SPI_HOST_ID = SPI2_HOST;
constexpr int PIN_SCLK = 18;
constexpr int PIN_MOSI = 23;
constexpr int PIN_MISO = -1; ///< 3-wire SPI, no MISO
constexpr int PIN_DC = 16;
constexpr int PIN_CS = 22;
constexpr int PIN_RST = 4;
constexpr int PIN_BL = 3;
} // namespace clarity::hal::board
