
#include "left_screen_view.h"

LeftScreenView::LeftScreenView(lv_obj_t* root, LvglTheme* theme)
    : root_(lv_obj_create(root)), theme_(theme) {
    lv_obj_set_size(root_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(root_, LV_FLEX_FLOW_COLUMN);
    // 可选：控制对齐方式
    lv_obj_set_flex_align(root_,
                          LV_FLEX_ALIGN_START,   // 主轴（垂直）起点
                          LV_FLEX_ALIGN_CENTER,  // 交叉轴（水平方向居中）
                          LV_FLEX_ALIGN_START);
    lv_obj_set_style_bg_opa(root_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(root_, 0, 0);
    lv_obj_set_style_outline_width(root_, 0, 0);
    lv_obj_set_style_pad_all(root_, 0, 0);
    // lv_obj_move_foreground(root_);
    // status_ = new StatusBar(root_);
    status_ = std::make_unique<StatusBar>(root_, theme);
    battery_timer_ = lv_timer_create(
        [](lv_timer_t* timer) {
            auto* self = static_cast<LeftScreenView*>(lv_timer_get_user_data(timer));
            if (!self) {
                return;
            }
            self->OnBatteryTimer();
        },
        500, this);
    lv_timer_pause(battery_timer_);
}

LeftScreenView::~LeftScreenView() {
    if (battery_timer_) {
        lv_timer_del(battery_timer_);
        battery_timer_ = nullptr;
    }
}

void LeftScreenView::Update(const SystemStatus& s) {
    if (!is_charging_) {
        status_->UpdateBattery(s.battery);
    }
    // status_->UpdatePowerConnected(s.power_connected);
    status_->UpdateWifi(s.wifi_icon);
    status_->UpdateBluetooth(s.bluetooth);
}

void LeftScreenView::StartCharging(int level) {
    battery_level_ = level;

    if (!is_charging_) {
        lv_timer_resume(battery_timer_);
        is_charging_ = true;
        // battery_anim_index_ = GetLevel(battery_level_);
        battery_anim_level_ = battery_level_;
    }
}

void LeftScreenView::UpdateStateOfCharge(int level) { battery_level_ = level; }

void LeftScreenView::StopCharging(int level) {
    if (is_charging_) {
        lv_timer_pause(battery_timer_);
        is_charging_ = false;
    }
    status_->UpdateBattery(level);
}

void LeftScreenView::setVisible(bool v) {
    if (v) {
        lv_obj_clear_flag(root_, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(root_, LV_OBJ_FLAG_HIDDEN);
    }
}

lv_obj_t* LeftScreenView::raw() { return root_; }

void LeftScreenView::OnBatteryTimer() {
    if (!status_) {
        return;
    }
    battery_anim_level_ += 20;
    if (battery_anim_level_ >= 100) {
        battery_anim_level_ = battery_level_;
    }
    status_->UpdateBattery(battery_anim_level_);
}
