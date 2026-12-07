#include "hal/board_io.h"

#include <Arduino.h>

#include "hal/board.h"

namespace clarity::hal
{
void BoardIo::Begin()
{
    analogReadResolution(board::ADC_RESOLUTION_BITS);
    analogSetAttenuation(static_cast<adc_attenuation_t>(board::ADC_ATTENUATION_DB));
}

void BoardIo::PinMode(int pin, int mode)
{
    ::pinMode(pin, mode);
}

bool BoardIo::DigitalRead(int pin)
{
    return ::digitalRead(pin) != 0;
}

uint16_t BoardIo::AnalogRead(int pin)
{
    return ::analogRead(pin);
}

uint16_t BoardIo::AnalogReadMilliVolts(int pin)
{
    return static_cast<uint16_t>(::analogReadMilliVolts(pin));
}
} // namespace clarity::hal
