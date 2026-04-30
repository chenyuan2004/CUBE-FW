#include "dual_pwm_backlight.h"

class DualPwmBacklight::Impl {
public:
    Impl(ledc_timer_t timer_num, gpio_num_t pin, ledc_channel_t channel,
         bool output_invert = false) {
        // Setup LEDC peripheral for PWM backlight control
        const ledc_channel_config_t backlight_channel = {.gpio_num = pin,
                                                         .speed_mode = LEDC_LOW_SPEED_MODE,
                                                         .channel = channel,
                                                         .intr_type = LEDC_INTR_DISABLE,
                                                         .timer_sel = timer_num,
                                                         .duty = 0,
                                                         .hpoint = 0,
                                                         .flags = {
                                                             .output_invert = output_invert,
                                                         }};
        ESP_ERROR_CHECK(ledc_channel_config(&backlight_channel));
        channel_ = channel;
    }

    ~Impl() { ledc_stop(LEDC_LOW_SPEED_MODE, channel_, 0); }

    void SetBrightness(uint8_t brightness) {
        // LEDC resolution set to 10bits, thus: 100% = 1023
        uint32_t duty_cycle = (1023 * brightness) / 100;
        ledc_set_duty(LEDC_LOW_SPEED_MODE, channel_, duty_cycle);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, channel_);
    }

private:
    ledc_channel_t channel_;
};

DualPwmBacklight::DualPwmBacklight(ledc_timer_t timer_num, gpio_num_t pin_0, gpio_num_t pin_1,
                                   ledc_channel_t channel_0, ledc_channel_t channel_1,
                                   bool output_invert, uint32_t freq_hz)
    : Backlight() {
    const ledc_timer_config_t backlight_timer = {.speed_mode = LEDC_LOW_SPEED_MODE,
                                                 .duty_resolution = LEDC_TIMER_10_BIT,
                                                 .timer_num = timer_num,
                                                 .freq_hz = freq_hz,
                                                 .clk_cfg = LEDC_AUTO_CLK,
                                                 .deconfigure = false};
    ESP_ERROR_CHECK(ledc_timer_config(&backlight_timer));
    backlight_0 = std::make_unique<Impl>(timer_num, pin_0, channel_0, output_invert);
    backlight_1 = std::make_unique<Impl>(timer_num, pin_1, channel_1, output_invert);
}

DualPwmBacklight::~DualPwmBacklight() = default;

void DualPwmBacklight::SetBrightnessImpl(uint8_t brightness) {
    backlight_0->SetBrightness(brightness);
    backlight_1->SetBrightness(brightness);
}
