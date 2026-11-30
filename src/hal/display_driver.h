#pragma once

#define LGFX_USE_V1

// Third-party header: keep project warning flags from firing inside it
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wnon-virtual-dtor"
#pragma GCC diagnostic ignored "-Woverloaded-virtual"
#include <LovyanGFX.hpp>
#pragma GCC diagnostic pop
#include "hal/board.h"
#include <cstddef>
#include <lvgl.h>

/**
 * @class DisplayDriver
 * @brief LovyanGFX GC9A01 driver plus the LVGL display, its draw buffers and the backlight (A-06)
 *
 * @hardware_target ESP32-WROOM-32 (NodeMCU-32S), 1.28" round GC9A01 240x240 display on SPI2_HOST
 * @buffer_strategy Two partial-render buffers of BUFFER_LINE_COUNT lines each, allocated in `Begin()` with
 * `heap_caps_malloc(MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)` (D-18)
 * @memory_usage 2 * 240 * 60 * 2 bytes = 57,600 bytes
 * @thread_safety Single task: everything runs on the Arduino loop task (C-09)
 */
class DisplayDriver : public lgfx::LGFX_Device
{
  public:
    // ========== Constructors and Destructor ==========
    DisplayDriver();
    DisplayDriver(const DisplayDriver &) = delete;
    DisplayDriver &operator=(const DisplayDriver &) = delete;
    ~DisplayDriver() override;

    // ========== Public Interface Methods ==========
    /// Initialises the panel, LVGL and the draw buffers. Returns false (and leaves LVGL without a display) if the
    /// buffers cannot be allocated.
    bool Begin();
    lv_obj_t *GetScreen() const;
    bool IsReady() const;

    /// Sets the backlight from the brightness setting (0 to 100 %, D-05a); 100 % is BACKLIGHT_FULL_PWM
    void SetBrightness(uint8_t percent);

  private:
    // ========== Static Methods ==========
    static void DisplayFlushCallback(lv_display_t *display, const lv_area_t *area, unsigned char *data);

    // ========== Private Data Members ==========
    lv_obj_t *screen_{};

    lgfx::Panel_GC9A01 panel_instance_; // Waveshare Round 1.28inch LCD Display Module
    lgfx::Light_PWM light_instance_;
    lgfx::Bus_SPI bus_instance_;

    // Two partial-render buffers of 60 lines each (a quarter of the 240 line screen), RGB565 at 2 bytes per pixel:
    // 240 * 60 * 2 = 28,800 bytes per buffer.
    static constexpr unsigned int BUFFER_LINE_COUNT = 60;
    static constexpr size_t BUFFER_BYTES = static_cast<size_t>(clarity::hal::board::SCREEN_WIDTH) * BUFFER_LINE_COUNT *
                                           clarity::hal::board::BYTES_PER_PIXEL;
    uint8_t *buffers_[2]{};
};
