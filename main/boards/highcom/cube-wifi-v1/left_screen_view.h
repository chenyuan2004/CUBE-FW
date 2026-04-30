#pragma once
#include "lvgl.h"
#include "system_status.h"
#include "status_bar.h"
#include "lvgl_theme.h"

class LeftScreenView {
public:
    LeftScreenView(lv_obj_t* root, LvglTheme* theme);
    ~LeftScreenView();
    void Update(const SystemStatus& s);
    void StartCharging(int level = 0);
    void UpdateStateOfCharge(int level);
    void StopCharging(int level = 0);
    void setVisible(bool v);
    lv_obj_t* raw();

private:
    lv_obj_t* root_;
    LvglTheme* theme_;
    std::unique_ptr<StatusBar> status_;
    lv_timer_t* battery_timer_{};
    bool is_charging_{};
    int battery_anim_level_{};  // 充电时的动态电量
    int battery_level_{};       // 当前电量（0~100）
    void OnBatteryTimer();
};
