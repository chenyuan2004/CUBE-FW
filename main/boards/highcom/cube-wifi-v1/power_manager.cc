#include "power_manager.h"
#include <algorithm>
#include "settings.h"
#include "battery.h"

#define TAG "power_manager"

// static int CalculateBatteryLevel(int battery_voltage_mv);
namespace {
int CalculateBatteryLevel(int current_level, int max_level);
int LoadMaxLevelFromNVS(void);
void StoreMaxLevelToNVS(int max_raw_level);
}  // namespace

void PowerManager::CheckBatteryStatus() {
    auto& gauge = BatteryGauge::GetInstance();
    auto& charger = SmartCharger::GetInstance();
    charger.UpdateStatus();

    const auto is_low_battery = charger.IsLowVoltage();
    auto battery_level = gauge.GetStateOfCharge();

    const auto is_discharging = !charger.IsPowerGood();
    const auto is_charging = charger.IsCharging();
    const auto charge_done = charger.IsChargeDone();

    // if (!is_discharging) {
    charger.ResetWatchdog();
    // }

    if (is_discharging_ != is_discharging) {
        is_discharging_ = is_discharging;
        if (on_power_connected_changed_) {
            on_power_connected_changed_(!is_discharging_);
        }
    }

    if (is_charging_ != is_charging) {
        is_charging_ = is_charging;
        if (on_charging_status_changed_) {
            on_charging_status_changed_(is_charging_);
        }
    }

    if (is_low_battery_ != is_low_battery) {  // not use
        is_low_battery_ = is_low_battery;
        if (on_low_battery_status_changed_) {
            on_low_battery_status_changed_(is_low_battery_);
        }
    }

    if (charge_done) {
        int diff = std::abs(max_raw_level_ - battery_level);
        if (diff > 5) {
            max_raw_level_ = battery_level;
            StoreMaxLevelToNVS(max_raw_level_);
        }
    }

    if (battery_update_paused_) {
        return;
    }

    // auto battery_voltage_mv = gauge.GetVoltage();
    // battery_level_ = CalculateBatteryLevel(battery_voltage_mv);
    battery_level_ = CalculateBatteryLevel(battery_level, max_raw_level_);
}

PowerManager::PowerManager(i2c_bus_handle_t bus) {
    auto& battry_gauge = BatteryGauge::GetInstance();
    battry_gauge.Initialize(bus);
    auto& smart_charger = SmartCharger::GetInstance();
    smart_charger.Initialize(bus);

    // 创建电池电量检查定时器
    esp_timer_create_args_t timer_args = {
        .callback =
            [](void* arg) {
                PowerManager* self = static_cast<PowerManager*>(arg);
                self->CheckBatteryStatus();
            },
        .arg = this,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "battery_check_timer",
        .skip_unhandled_events = true,
    };
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &timer_handle_));
    ESP_ERROR_CHECK(esp_timer_start_periodic(timer_handle_, 1000000));
    max_raw_level_ = LoadMaxLevelFromNVS();
}

PowerManager::~PowerManager() {
    if (timer_handle_) {
        esp_timer_stop(timer_handle_);
        esp_timer_delete(timer_handle_);
    }
}

bool PowerManager::IsCharging() {
    // 如果电量已经满了，则不再显示充电中
    if (battery_level_ == 100) {
        return false;
    }
    return is_charging_;
}

bool PowerManager::IsDischarging() { return is_discharging_; }

uint8_t PowerManager::GetBatteryLevel() { return battery_level_; }

// 暂停/恢复电量更新（用于动作执行时屏蔽更新）, 只在测量电压方式估算电量时使用
void PowerManager::PauseBatteryUpdate() {
    // battery_update_paused_ = true;
}
void PowerManager::ResumeBatteryUpdate() {
    // battery_update_paused_ = false;
}

void PowerManager::OnLowBatteryStatusChanged(std::function<void(bool)> callback) {
    on_low_battery_status_changed_ = std::move(callback);
}

void PowerManager::OnChargingStatusChanged(std::function<void(bool)> callback) {
    on_charging_status_changed_ = std::move(callback);
}

void PowerManager::OnPowerConnectedChanged(std::function<void(bool)> callback) {
    on_power_connected_changed_ = std::move(callback);
}

void PowerManager::shutdown() {
    // esp_deep_sleep_start();
#if 0
        if (!new_charging_status && shutdown_first_) {
            shutdown_first_ = false;
            gpio_set_level(DISPLAY_BACKLIGHT_PIN, 0);
            for (int i = 1; i < 15; i++) {
                gpio_set_level(Power_Control, 1);
                vTaskDelay(pdMS_TO_TICKS(100));
                gpio_set_level(Power_Control, 0);
                vTaskDelay(pdMS_TO_TICKS(100));
                ESP_LOGI("PowerManager", "触发开关机控制");
            }
            ESP_LOGI("PowerManager", "关机失败，进入深睡眠");
            esp_deep_sleep_start();
        } else {
            ESP_LOGI("PowerManager", "检测到插入usb，无法关机");
        }
#endif
}

#if 0
static int CalculateBatteryLevel(int battery_voltage_mv) {
    int battery_level = 0;

    // 定义电池电量区间（基于实际电池电压，单位mV）
    constexpr struct {
        uint16_t voltage_mv;  // 电池电压（mV）
        uint8_t level;        // 电量百分比
    } levels[] = {
        {3500, 0},   // 3.5V
        {3640, 20},  // 3.64V
        {3760, 40},  // 3.76V
        {3880, 60},  // 3.88V
        {4000, 80},  // 4.0V
        {4200, 100}  // 4.2V
    };

    // 低于最低值时
    if (battery_voltage_mv <= levels[0].voltage_mv) {
        battery_level = 0;
    }
    // 高于最高值时
    else if (battery_voltage_mv >= levels[5].voltage_mv) {
        battery_level = 100;
    } else {
        // 线性插值计算中间值
        for (int i = 0; i < 5; i++) {
            if (battery_voltage_mv >= levels[i].voltage_mv &&
                battery_voltage_mv < levels[i + 1].voltage_mv) {
                float ratio = static_cast<float>(battery_voltage_mv - levels[i].voltage_mv) /
                              (levels[i + 1].voltage_mv - levels[i].voltage_mv);
                battery_level = levels[i].level + ratio * (levels[i + 1].level - levels[i].level);
                break;
            }
        }
    }
    return battery_level;
}
#endif

namespace {
// max_level: 充电完成时从电量计读出的电量
// current_level: 当前从电量计读出的电量
int CalculateBatteryLevel(int current_level, int max_level) {
    const int ratio = 100 * 100 / max_level;
    auto level = current_level * ratio / 100;
    if (level > 100) {
        level = 100;
    }
    return level;
}

int LoadMaxLevelFromNVS(void) {
    Settings settings("cube_battery", false);
    auto max_level = settings.GetInt("max_level", 100);
    ESP_LOGI("power_manage", "load max battery level: %d", max_level);
    return std::clamp(max_level, 0L, 100L);
}

void StoreMaxLevelToNVS(int max_raw_level) {
    Settings settings("cube_battery", true);
    settings.SetInt("max_level", max_raw_level);
    ESP_LOGI("power_manage", "store max battery level: %d", max_raw_level);
}
}  // namespace
