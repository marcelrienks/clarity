#include "app/app.h"
#include "definitions/version.h"
#include <Arduino.h>
#include <optional>

namespace
{
// Constructed in setup(): no static-init work and no heap. Everything runs on the Arduino loop task (C-09)
std::optional<clarity::App> app;
} // namespace

void setup()
{
    log_i("Starting Clarity application...");
    log_i("Clarity %s (%s build)", clarity::build_info::VERSION, clarity::build_info::TYPE);
    app.emplace();
    if (!app->Begin())
    {
        app->EnterFatalState();
    }
}

void loop()
{
    if (app)
    {
        app->Tick();
    }
}
