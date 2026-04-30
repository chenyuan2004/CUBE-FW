#pragma once

#include <memory>
#include "driver/ledc.h"
#include "board.h"
#include "config.h"

class DualPwmBacklight : public Backlight {
public:
    DualPwmBacklight(ledc_timer_t timer_num, gpio_num_t pin_0, gpio_num_t pin_1,
                     ledc_channel_t channel_0, ledc_channel_t channel_1, bool output_invert = false,
                     uint32_t freq_hz = 25000);
    ~DualPwmBacklight();
    void SetBrightnessImpl(uint8_t brightness) override;

private:
    class Impl;
    std::unique_ptr<Impl> backlight_0;
    std::unique_ptr<Impl> backlight_1;
};
