#include "utilities/test_inject.h"

#ifdef CLARITY_TEST_INJECT_ERROR

    #include <Arduino.h>

    #include "hal/board.h"
    #include "managers/error_manager.h"
    #include "utilities/logging.h"

namespace
{
clarity::hal::BoardIo *gpio = nullptr;
bool previous_state = false;
} // namespace

void test_inject::Begin(clarity::hal::BoardIo *board_io)
{
    gpio = board_io;
    if (!gpio)
    {
        return;
    }

    gpio->PinMode(clarity::hal::board::PIN_DEBUG_ERROR, INPUT);
    previous_state = gpio->DigitalRead(clarity::hal::board::PIN_DEBUG_ERROR);
    log_t("Test error injection armed");
}

void test_inject::Poll()
{
    if (!gpio)
    {
        return;
    }

    bool state = gpio->DigitalRead(clarity::hal::board::PIN_DEBUG_ERROR);
    if (state && !previous_state)
    {
        ErrorManager::Instance().ReportError(ErrorLevel::ERROR, "TestInject", "Injected test error");
    }
    previous_state = state;
}

#endif // CLARITY_TEST_INJECT_ERROR
