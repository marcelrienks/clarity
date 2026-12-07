#include "utilities/test_inject.h"

#ifdef CLARITY_TEST_INJECT_ERROR

    #include <Arduino.h>
    #include <cassert>

    #include "hal/board.h"
    #include "utilities/error_report.h"
    #include "utilities/logging.h"

namespace clarity
{

namespace
{
clarity::hal::BoardIo *gpio = nullptr;
clarity::core::ErrorLog *errors = nullptr;
bool previous_state = false;
} // namespace

void test_inject::Begin(clarity::hal::BoardIo *board_io, clarity::core::ErrorLog *error_log)
{
    assert(board_io != nullptr && error_log != nullptr); // App passes its own members
    gpio = board_io;
    errors = error_log;

    gpio->PinMode(clarity::hal::board::PIN_DEBUG_ERROR, INPUT);
    previous_state = gpio->DigitalRead(clarity::hal::board::PIN_DEBUG_ERROR);
    log_t(test_events::TEST_ERROR_INJECTION_ARMED);
}

void test_inject::Poll()
{
    if (!gpio || !errors)
    {
        return;
    }

    bool state = gpio->DigitalRead(clarity::hal::board::PIN_DEBUG_ERROR);
    if (state && !previous_state)
    {
        clarity::ReportError(*errors, clarity::core::ErrorLevel::Error, "TestInject", "Injected test error");
    }
    previous_state = state;
}

} // namespace clarity

#endif // CLARITY_TEST_INJECT_ERROR
