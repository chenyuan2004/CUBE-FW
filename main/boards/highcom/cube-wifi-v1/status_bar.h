#pragma once

#include "lvgl.h"
#include "lvgl_theme.h"

class StatusBar {
public:
    StatusBar(lv_obj_t* parent, LvglTheme* theme);
    ~StatusBar();
    void UpdateWifi(const char* icon);
    void UpdatePowerConnected(bool v);
    void UpdateBluetooth(bool v);
    void UpdateBattery(int battery_level);
    lv_obj_t* raw();

private:
    class Icon;
    lv_obj_t* bar_{};
    LvglTheme* theme_{};
    std::unique_ptr<Icon> wifi_{};
    std::unique_ptr<Icon> battery_{};
    std::unique_ptr<Icon> bluetooth_{};
    std::unique_ptr<Icon> power_connected_{};
};
