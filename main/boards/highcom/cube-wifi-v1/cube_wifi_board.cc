#include "cube_wifi_board.h"
#include "esp_log.h"
#include "application.h"
#include "codecs/no_audio_codec.h"
#include "assets/lang_config.h"
#include "settings.h"
#include "battery.h"
#include "hw_multi.h"
#include "dual_pwm_backlight.h"

#define TAG "cube_wifi_board"

#define DISPLAY_TYPE_NO_DISPLAY 0
#define DISPLAY_TYPE_LCD 1

#define DISPLAY_TYPE (DISPLAY_TYPE_LCD)

#if DISPLAY_TYPE == DISPLAY_TYPE_NO_DISPLAY
#include "display/display.h"  // 使用NoDisplay类
#elif DISPLAY_TYPE == DISPLAY_TYPE_LCD
#include "display/lcd_display.h"
#endif

CubeWifiBoard::CubeWifiBoard() : magic_button_{MAGIC_BUTTON_GPIO} {
    InitializeButtons();
    InitializeDisplay();
    InitializeI2c();
    InitializeServo();
    InitializePowerSaveTimer();
    InitializePowerManager(i2c_bus_);
    InitializeTools();
    if ((BSP_BACKLIGHT_LEDC_CHANNEL_0_PIN != GPIO_NUM_NC) &&
        (BSP_BACKLIGHT_LEDC_CHANNEL_1_PIN != GPIO_NUM_NC)) {
        GetBacklight()->RestoreBrightness();
    }
}

AudioCodec* CubeWifiBoard::GetAudioCodec() {
#ifdef AUDIO_I2S_METHOD_SIMPLEX
    static NoAudioCodecSimplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                                           AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK,
                                           AUDIO_I2S_SPK_GPIO_DOUT, AUDIO_I2S_MIC_GPIO_SCK,
                                           AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN);
#else
    static NoAudioCodecDuplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                                          AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS,
                                          AUDIO_I2S_GPIO_DOUT, AUDIO_I2S_GPIO_DIN);
#endif
    return &audio_codec;
}

Backlight* CubeWifiBoard::GetBacklight() {
    static DualPwmBacklight backlight(BSP_BACKLIGHT_LEDC_TIMER, BSP_BACKLIGHT_LEDC_CHANNEL_0_PIN,
                                      BSP_BACKLIGHT_LEDC_CHANNEL_1_PIN,
                                      BSP_BACKLIGHT_LEDC_CHANNEL_0, BSP_BACKLIGHT_LEDC_CHANNEL_1);
    return &backlight;
}

bool CubeWifiBoard::GetBatteryLevel(int& level, bool& charging, bool& discharging) {
    static bool last_discharging = false;
    charging = power_manager_->IsCharging();
    discharging = power_manager_->IsDischarging();

    if (discharging != last_discharging) {
        power_save_timer_->SetEnabled(discharging);
        last_discharging = discharging;
    }

    level = power_manager_->GetBatteryLevel();
    return true;
}

void CubeWifiBoard::SetPowerSaveLevel(PowerSaveLevel level) {
    if (level != PowerSaveLevel::LOW_POWER) {
        power_save_timer_->WakeUp();
    }
    WifiBoard::SetPowerSaveLevel(level);
}

void CubeWifiBoard::InitializeDisplay() {
#if DISPLAY_TYPE == DISPLAY_TYPE_NO_DISPLAY
    displays_[0] = new NoDisplay();
#elif DISPLAY_TYPE == DISPLAY_TYPE_LCD
    size_t panel_count = 0;
    ESP_ERROR_CHECK(hw_multi_lcd_init(panels_, HW_MULTI_DISPLAY_COUNT, &panel_count));
    display_ = new CubeDisplay(panels_[0].panel_io, panels_[0].panel, panels_[1].panel_io,
                               panels_[1].panel);
#endif
}

void CubeWifiBoard::InitializeButtons() {
    magic_button_.OnClick([this]() {
        ESP_LOGI(TAG, "magic button pressed");
        if (in_sleep_mode_) {
            power_save_timer_->WakeUp();
            return;
        }
        auto& app = Application::GetInstance();
        if (app.GetDeviceState() == kDeviceStateStarting) {
            EnterWifiConfigMode();
            return;
        }
        app.ToggleChatState();
    });

    magic_button_.OnDoubleClick([this]() {
        ESP_LOGI(TAG, "magic-button duble click");
#if ENABLE_DEBUG_CHARGE_MODE
        static bool debug_visable = false;
        debug_visable = !debug_visable;
        display_->SetVisible(CubeDisplay::Page::DEBUG, debug_visable);
#endif
    });
    magic_button_.OnLongPress([this]() {
        ESP_LOGI(TAG, "magic-button long press");
        auto codec = GetAudioCodec();
        auto volume = codec->output_volume() + 10;
        if (volume > 100) {
            volume = 10;
        }
        codec->SetOutputVolume(volume);
        ESP_LOGI(TAG, "VOLUME: %d", volume);
        // GetDisplay()->ShowNotification(Lang::Strings::VOLUME + std::to_string(volume));
    });
    magic_button_.OnMultipleClick(
        [this]() {
            ESP_LOGI(TAG, "magic-button press 5 times: reset ota_url");
            Settings settings("wifi", true);
            settings.SetString("ota_url", "");
        },
        5);
}

void CubeWifiBoard::InitializeI2c() {
    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = I2C_MASTER_SDA_IO;
    conf.scl_io_num = I2C_MASTER_SCL_IO;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = I2C_MASTER_FREQ_HZ;

    i2c_bus_ = i2c_bus_create(I2C_MASTER_NUM, &conf);  // create i2c_bus
}

void CubeWifiBoard::InitializeServo() {
    servo_config_t servo_cfg = {};
    servo_cfg.max_angle = 180;
    servo_cfg.min_width_us = 500;
    servo_cfg.max_width_us = 2500;
    servo_cfg.freq = 50;
    servo_cfg.timer_number = BSP_SERVO_LEDC_TIMER;
    servo_cfg.channels.servo_pin[0] = BSP_SERVO_LEDC_CHANNEL_0_PIN;
    servo_cfg.channels.servo_pin[1] = BSP_SERVO_LEDC_CHANNEL_1_PIN;
    servo_cfg.channels.ch[0] = BSP_SERVO_LEDC_CHANNEL_0;
    servo_cfg.channels.ch[1] = BSP_SERVO_LEDC_CHANNEL_1;
    servo_cfg.channel_number = 2;

    servo_ = std::make_unique<Servo>(&servo_cfg);
}

void CubeWifiBoard::InitializePowerSaveTimer() {
    power_save_timer_ = std::make_unique<PowerSaveTimer>(-1, 60);
    power_save_timer_->OnEnterSleepMode([this]() {
        ESP_LOGI(TAG, "Enabling sleep mode");
        display_->SetChatMessage("system", "");
        display_->SetEmotion("sleepy");
        GetBacklight()->SetBrightness(5);
        in_sleep_mode_ = true;
    });
    power_save_timer_->OnExitSleepMode([this]() {
        display_->SetChatMessage("system", "");
        display_->SetEmotion("neutral");
        GetBacklight()->RestoreBrightness();
        in_sleep_mode_ = false;
    });
    power_save_timer_->OnShutdownRequest([this]() {
        ESP_LOGI(TAG, "Shutting down");
        power_manager_->shutdown();
    });
    power_save_timer_->SetEnabled(true);
}

void CubeWifiBoard::InitializePowerManager(i2c_bus_handle_t bus) {
    power_manager_ = std::make_unique<PowerManager>(bus);
    power_manager_->OnPowerConnectedChanged([this](bool power_connected) {
        power_save_timer_->SetEnabled(!power_connected);
        if (power_connected) {
            Application::GetInstance().Schedule(
                []() { Application::GetInstance().PlaySound(Lang::Sounds::OGG_SUCCESS); });
        }
    });
}

DECLARE_BOARD(CubeWifiBoard);
