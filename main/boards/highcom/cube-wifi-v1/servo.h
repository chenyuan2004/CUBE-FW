#pragma once
#include <memory>
#include "iot_servo.h"

class Servo {
    class Impl;
    std::unique_ptr<Impl> impl_;

public:
    Servo(servo_config_t* config);
    ~Servo();
    // ch: 0/1, angle: 0-180
    void SetTarget(uint8_t ch, int angle);
    void CalibrateFlat(uint8_t ch);
};
