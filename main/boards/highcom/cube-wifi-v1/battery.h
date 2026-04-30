#pragma once

#include "sy6302.h"
#include "sy6105.h"

class BatteryGauge {
public:
    static BatteryGauge& GetInstance() {
        static BatteryGauge instance;
        return instance;
    }
    // Delete copy constructor and assignment operator
    BatteryGauge(const BatteryGauge&) = delete;
    BatteryGauge& operator=(const BatteryGauge&) = delete;

    void Initialize(i2c_bus_handle_t bus);
    int GetCurrent();
    int GetVoltage();
    int GetStateOfCharge();

private:
    BatteryGauge() = default;
    ~BatteryGauge();

private:
    sy6302_handle_t sy_handle_ = nullptr;
};

class SmartCharger {
public:
    enum Status : uint8_t {
        NONE = 0,
        CHARGING = 1 << 0,     // 0x01
        LOW_VOLTAGE = 1 << 1,  // 0x02
        POWER_GOOD = 1 << 2,
        CHARGE_DONE = 1 << 3,
    };

public:
    static SmartCharger& GetInstance() {
        static SmartCharger instance;
        return instance;
    }

    // Delete copy constructor and assignment operator
    SmartCharger(const SmartCharger&) = delete;
    SmartCharger& operator=(const SmartCharger&) = delete;
    void Initialize(i2c_bus_handle_t bus);
    void ResetWatchdog();
    void UpdateStatus();
    bool IsCharging() const { return status_ & CHARGING; }
    bool IsLowVoltage() const { return status_ & LOW_VOLTAGE; }
    bool IsPowerGood() const { return status_ & POWER_GOOD; }
    bool IsChargeDone() const { return status_ & CHARGE_DONE; }
    uint8_t GetStatus0();
    uint8_t GetStatus2();

private:
    SmartCharger() = default;
    ~SmartCharger();
    void SetIcc();

private:
    sy6105_handle_t sy_handle_{nullptr};
    uint8_t status_{NONE};
};