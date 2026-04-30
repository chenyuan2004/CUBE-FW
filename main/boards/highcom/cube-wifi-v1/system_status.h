#pragma once

struct SystemStatus {
    // bool wifi{false};
    const char* wifi_icon{};
    bool charging{false};
    bool bluetooth{false};
    bool power_connected{false};
    int battery{-1};
    int hour{0};
    int min{0};
};
