#include <cassert>
#include "battery.h"
#include "esp_log.h"

#define TAG "battery"

void BatteryGauge::Initialize(i2c_bus_handle_t bus) {
    if (sy_handle_) {
        return;
    }

    sy6302_config_t sy_config = {
        .i2c_bus = bus,
    };
    sy_handle_ = sy6302_create(&sy_config);
}

BatteryGauge::~BatteryGauge() {
    assert(sy_handle_);
    sy6302_delete(sy_handle_);
}

int BatteryGauge::GetCurrent() {
    assert(sy_handle_);
    return static_cast<int>(sy6302_get_current(sy_handle_));
}

int BatteryGauge::GetVoltage() {
    assert(sy_handle_);
    return static_cast<int>(sy6302_get_voltage(sy_handle_));
}

int BatteryGauge::GetStateOfCharge() {
    assert(sy_handle_);
    return static_cast<int>(sy6302_get_state_of_charge(sy_handle_));
}

void SmartCharger::Initialize(i2c_bus_handle_t bus) {
    if (sy_handle_) {
        return;
    }

    sy6105_config_t sy_config = {
        .i2c_bus = bus,
    };
    sy_handle_ = sy6105_create(&sy_config);
}

SmartCharger::~SmartCharger() {
    assert(sy_handle_);
    sy6105_delete(sy_handle_);
}

uint8_t SmartCharger::GetStatus0() {
    assert(sy_handle_);
    return (sy6105_get_status0(sy_handle_));
}

void SmartCharger::SetIcc() {
    assert(sy_handle_);
    sy6105_set_icc(sy_handle_);
}

uint8_t SmartCharger::GetStatus2() {
    assert(sy_handle_);
    return (sy6105_get_status2(sy_handle_));
}

void SmartCharger::ResetWatchdog() {
    assert(sy_handle_);
    sy6105_reset_watchdog(sy_handle_);
}

void SmartCharger::UpdateStatus() {
    assert(sy_handle_);
    uint8_t status2 = sy6105_get_status2(sy_handle_);
    uint8_t status0 = sy6105_get_status0(sy_handle_);

    if (SY6105_IS_BAT_LOWV(status2)) {
        status_ |= LOW_VOLTAGE;
    } else {
        status_ &= static_cast<uint8_t>(~LOW_VOLTAGE);
    }

    if (SY6105_VBUS_PG_STAT(status0)) {
        status_ |= POWER_GOOD;
    } else {
        status_ &= static_cast<uint8_t>(~POWER_GOOD);
    }

    uint8_t mode = SY6105_WORING_MODE(status2);
    uint8_t charge_status = SY6105_CHARGE_STATUS(status0);

    if (mode == SY6105_WORKING_MODE_CHARGING && charge_status != SY6105_CHARGE_DONE) {
        status_ |= CHARGING;
    } else {
        status_ &= static_cast<uint8_t>(~CHARGING);
    }

    if (charge_status == SY6105_CHARGE_DONE) {
        status_ |= CHARGE_DONE;
    } else {
        status_ &= static_cast<uint8_t>(~CHARGE_DONE);
    }
}
