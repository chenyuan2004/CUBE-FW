#pragma once
#if 0
#include <functional>
#include "system_status.h"

class SystemBus {
public:
    using Callback = std::function<void(const SystemState&)>;

    void subscribe(Callback cb) {
        cb_ = cb;
        cb(state_);
    }

    void setState(const SystemState& s) {
        state_ = s;
        if (cb_)
            cb_(state_);
    }

    const SystemState& get() const { return state_; }

private:
    SystemState state_;
    Callback cb_;
};
#endif
#pragma once
#include <functional>
#include <vector>
#include "system_status.h"

class SystemBus {
public:
    using Callback = std::function<void(const SystemStatus&)>;

    void subscribe(Callback cb) {
        // subs_.push_back(cb);
        cb_ = cb;
        cb(state_);  // 初始化同步
    }

    void setWifi(const char* icon) {
        if (state_.wifi_icon == icon)  // 同地址 or 都是 nullptr
            return;

        if (state_.wifi_icon && icon && strcmp(state_.wifi_icon, icon) == 0)
            return;

        state_.wifi_icon = icon;
        notify();
    }

    void setPowerConnected(bool v) {
        if (state_.power_connected == v)
            return;
        state_.power_connected = v;
        // notify();
    }

    void setBluetooth(bool v) {
        if (state_.bluetooth == v)
            return;
        state_.bluetooth = v;
        notify();
    }

    void setBattery(int v) {
        if (state_.battery == v)
            return;
        state_.battery = v;
        notify();
    }

    void setTime(int h, int m) {
        if (state_.hour == h && state_.min == m)
            return;
        state_.hour = h;
        state_.min = m;
        notify();
    }

    const SystemStatus& get() const { return state_; }

private:
    void notify() {
        if (cb_) {
            cb_(state_);
        }
        // for (auto& cb : subs_)
        //     cb(state_);
    }

private:
    SystemStatus state_;
    // std::vector<Callback> subs_;
    Callback cb_;
};
