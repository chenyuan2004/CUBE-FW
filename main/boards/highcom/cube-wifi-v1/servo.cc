#include <cmath>
#include <algorithm>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h"
#include "esp_log.h"

#include "servo.h"
#include "config.h"
#include "settings.h"

#define TAG "servo"

// 精度倍率（10 = 0.1°）
#define SERVO_SCALE 10

static constexpr const char* kLeftHandAngleKey = "left_angle";
static constexpr const char* kRightHandAngleKey = "right_angle";
static constexpr const char* kLeftHandOffsetKey = "left_offset";
static constexpr const char* kRightHandOffsetKey = "right_offset";

class Servo::Impl {
    static constexpr int kMaxChannel = 2;
    struct ServoCalib {
        // 比例系数（放大1000倍，避免浮点）
        // 实际 k = k / 1000.0
        int k;

        // 偏移量（单位：0.1°，即 ×10）
        int b;

        // 是否反向
        bool invert;
    };

    int channel_count_ = 0;
    int current_[kMaxChannel]{};
    int target_[kMaxChannel]{};
    int ch_[kMaxChannel]{};
    int speed_ = 20;  // 每次最多走0.5°
    int left_hand_angle_{};
    int right_hand_angle_{};
    ServoCalib calib_[kMaxChannel];
    TaskHandle_t action_task_handle_ = nullptr;

public:
    Impl(servo_config_t* config) {
        channel_count_ = config->channel_number;
        iot_servo_init(LEDC_LOW_SPEED_MODE, config);

        for (int i = 0; i < channel_count_; i++) {
            // 默认标定
            calib_[i].k = 1000;
            calib_[i].b = 0;
            calib_[i].invert = false;
            ch_[i] = config->channels.ch[i];
        }
        calib_[0].invert = true;

        LoadOffsetFromNVS();
        LoadAngleFromNVS();
#if 0
        current_[0] = MapMechToServo(0, 0);
        target_[0] = current_[0];
        current_[1] = 420;
        target_[1] = MapMechToServo(1, current_[1]);
#endif
        if (action_task_handle_ == nullptr) {
            xTaskCreate(UpdateTask, "update_servo", 1024 * 4, this, configMAX_PRIORITIES - 1,
                        &action_task_handle_);
        }
    }

    ~Impl() {
        if (action_task_handle_ != nullptr) {
            vTaskDelete(action_task_handle_);
            action_task_handle_ = nullptr;
        }
        iot_servo_deinit(LEDC_LOW_SPEED_MODE);
    }

    void ReadAngle(uint8_t channel, int& angle) {
        float angle_float;
        iot_servo_read_angle(LEDC_LOW_SPEED_MODE, ch_[channel], &angle_float);
        angle = static_cast<int>(angle_float);
    }

    // mech 0-180
    void SetTarget(uint8_t ch, int mech_angle) {
        if (ch >= channel_count_)
            return;

        mech_angle *= SERVO_SCALE;

        target_[ch] = MapMechToServo(ch, mech_angle);

        // if (action_task_handle_ == nullptr) {
        //     xTaskCreate(UpdateTask, "update_servo", 1024 * 4, this, configMAX_PRIORITIES - 1,
        //                 &action_task_handle_);
        // }
    }

    void LoadAngleFromNVS() {
        Settings settings("cube_servo", false);
        int left_hand_angle = settings.GetInt(kLeftHandAngleKey, 90);
        int right_hand_angle = settings.GetInt(kRightHandAngleKey, 90);

        left_hand_angle = std::clamp(left_hand_angle, 0, 180);
        right_hand_angle = std::clamp(right_hand_angle, 0, 180);
        SetTarget(0, left_hand_angle);
        SetTarget(1, right_hand_angle);
        current_[0] = target_[0];
        current_[1] = target_[1];
        ESP_LOGI(TAG, "%s, left_hand_angle %d, right_hand_angle %d", __func__, left_hand_angle,
                 right_hand_angle);
    }

    void LoadOffsetFromNVS() {
        Settings settings("cube_servo", false);
        int left_hand_offset = settings.GetInt(kLeftHandOffsetKey, 0);
        int right_hand_offset = settings.GetInt(kRightHandOffsetKey, 0);
        calib_[0].b = left_hand_offset;
        calib_[1].b = right_hand_offset;
        ESP_LOGI(TAG, "%s, left_hand_offset %d, right_hand_offset %d", __func__, left_hand_offset,
                 right_hand_offset);
    }

    void SaveOffset(uint8_t ch, int offset) {
        if (ch >= channel_count_) {
            return;
        }

        Settings settings("cube_servo", true);
        if (ch == 0) {
            settings.SetInt(kLeftHandOffsetKey, offset);
        } else {
            settings.SetInt(kRightHandOffsetKey, offset);
        }
    }

    void StoreAngle(uint8_t ch, int angle) {
        ESP_LOGI(TAG, "%s, ch %u, angle %d", __func__, ch, angle);
        if (ch >= channel_count_) {
            return;
        }
        if (angle < 0 || angle > 180) {
            return;
        }
        Settings settings("cube_servo", true);
        if (ch == 0) {
            settings.SetInt(kLeftHandAngleKey, angle);
        } else {
            settings.SetInt(kRightHandAngleKey, angle);
        }
    }

    // =======================
    // 标定接口（平举=90°）
    // =======================

    void CalibrateFlat(uint8_t ch) {
        if (ch >= channel_count_)
            return;

        float servo_angle = 0;
        iot_servo_read_angle(LEDC_LOW_SPEED_MODE, ch_[ch], &servo_angle);

        int servo = static_cast<int>(servo_angle * SERVO_SCALE);

        constexpr int mech_flat = 900;  // 90°

        calib_[ch].b = servo - mech_flat;
        SaveOffset(ch, calib_[ch].b);
        ESP_LOGI(TAG, "CH%d calibrated flat: offset b=%d", ch, calib_[ch].b);
    }

private:
    static void UpdateTask(void* arg) {
        auto self = static_cast<Impl*>(arg);

        while (true) {
            self->Update();
            vTaskDelay(pdMS_TO_TICKS(20));  // 50Hz
        }
    }

    void Update() {
        for (int ch = 0; ch < channel_count_; ch++) {
            int diff = target_[ch] - current_[ch];

            // 收敛（防抖）
            if (abs(diff) <= speed_) {
                current_[ch] = target_[ch];
            } else {
                int step = std::clamp(diff, -speed_, speed_);
                current_[ch] += step;
            }

            // 只在这里转 float
            float angle = current_[ch] / static_cast<float>(SERVO_SCALE);

            iot_servo_write_angle(LEDC_LOW_SPEED_MODE, ch_[ch], angle);
        }
    }

    int MapMechToServo(int ch, int mech) {
        const auto& c = calib_[ch];

        constexpr int min = 0;
        constexpr int max = 1800;

        int m = mech;

        // 1. 反向在 mech 层处理
        if (c.invert) {
            m = (min + max) - mech;
        }

        // 2. 再做标定
        int servo = (c.k * m) / 1000 + c.b;

        return std::clamp(servo, min, max);
    }
};

Servo::Servo(servo_config_t* config) : impl_(std::make_unique<Impl>(config)) {}
Servo::~Servo() = default;
void Servo::SetTarget(uint8_t ch, int mech_angle) {
    impl_->SetTarget(ch, mech_angle);
    impl_->StoreAngle(ch, mech_angle);
}
void Servo::CalibrateFlat(uint8_t ch) {
    impl_->CalibrateFlat(ch);
    impl_->StoreAngle(ch, 90);
}
