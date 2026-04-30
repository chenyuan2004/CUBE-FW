#pragma once
#include <functional>
#include <esp_timer.h>
#include "i2c_bus.h"

class PowerManager {
public:
    PowerManager(i2c_bus_handle_t bus);
    ~PowerManager();
    bool IsCharging();
    bool IsDischarging();
    uint8_t GetBatteryLevel();
    // 暂停/恢复电量更新（用于动作执行时屏蔽更新）, 只在测量电压方式估算电量时使用
    static void PauseBatteryUpdate();
    static void ResumeBatteryUpdate();
    void OnLowBatteryStatusChanged(std::function<void(bool)> callback);
    void OnChargingStatusChanged(std::function<void(bool)> callback);
    void OnPowerConnectedChanged(std::function<void(bool)> callback);
    void shutdown();

private:
    esp_timer_handle_t timer_handle_{};
    std::function<void(bool)> on_charging_status_changed_{};
    std::function<void(bool)> on_power_connected_changed_{};
    std::function<void(bool)> on_low_battery_status_changed_{};
    int battery_level_{};
    bool is_charging_{};
    bool is_discharging_{};
    bool is_low_battery_{};
    inline static bool battery_update_paused_{};
    int max_raw_level_{100};  // 充电芯片测得的最大电量
    void CheckBatteryStatus();
};
