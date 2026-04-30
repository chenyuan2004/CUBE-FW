#pragma once

#include "wifi_board.h"
#include "config.h"
#include "cube_display.h"
#include "servo.h"
#include "button.h"
#include "power_manager.h"
#include "power_save_timer.h"

class CubeWifiBoard : public WifiBoard {
public:
    CubeWifiBoard();
    AudioCodec* GetAudioCodec() override;
    Display* GetDisplay() override { return display_; }
    Backlight* GetBacklight() override;
    bool GetBatteryLevel(int& level, bool& charging, bool& discharging) override;
    void SetPowerSaveLevel(PowerSaveLevel level) override;

private:
    CubeDisplay* display_ = nullptr;
    Button magic_button_;
    hw_multi_panel_t panels_[HW_MULTI_DISPLAY_COUNT] = {0};
    i2c_bus_handle_t i2c_bus_{};
    std::unique_ptr<Servo> servo_{};
    std::unique_ptr<PowerManager> power_manager_{};
    std::unique_ptr<PowerSaveTimer> power_save_timer_{};
    bool in_sleep_mode_{};

    void InitializeDisplay();
    void InitializeButtons();
    void InitializeI2c();
    void InitializeServo();
    void InitializePowerSaveTimer();
    void InitializePowerManager(i2c_bus_handle_t bus);
    void InitializeTools();
};
