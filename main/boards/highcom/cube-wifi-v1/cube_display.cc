#include <mutex>
#include <cstring>
#include "cube_display.h"
#include "esp_check.h"
#include "settings.h"
#include "lvgl_theme.h"
#include "assets/lang_config.h"
#include "esp_lvgl_port.h"
#include "esp_psram.h"
#include "src/misc/cache/lv_cache.h"
#include "application.h"
#include "emoji_player.h"
#include "battery.h"
#include "wifi_manager.h"
#include "application.h"
#include "config.h"
#include "power_manager.h"

#define TAG "CubeDisplay"

LV_FONT_DECLARE(BUILTIN_TEXT_FONT);
LV_FONT_DECLARE(BUILTIN_ICON_FONT);
LV_FONT_DECLARE(font_awesome_30_4);
static void UpdateLowBatteryState(int battery_level, bool& is_low_voltage);

void DualLcdDisplay::InitializeLcdThemes() {
    auto text_font = std::make_shared<LvglBuiltInFont>(&BUILTIN_TEXT_FONT);
    auto icon_font = std::make_shared<LvglBuiltInFont>(&BUILTIN_ICON_FONT);
    auto large_icon_font = std::make_shared<LvglBuiltInFont>(&font_awesome_30_4);

    // light theme
    auto light_theme = new LvglTheme("light");
    light_theme->set_background_color(lv_color_hex(0xFFFFFF));
    light_theme->set_text_color(lv_color_hex(0x000000));
    light_theme->set_chat_background_color(lv_color_hex(0xE0E0E0));
    light_theme->set_user_bubble_color(lv_color_hex(0x00FF00));
    light_theme->set_assistant_bubble_color(lv_color_hex(0xDDDDDD));
    light_theme->set_system_bubble_color(lv_color_hex(0xFFFFFF));
    light_theme->set_system_text_color(lv_color_hex(0x000000));
    light_theme->set_border_color(lv_color_hex(0x000000));
    light_theme->set_low_battery_color(lv_color_hex(0x000000));
    light_theme->set_text_font(text_font);
    light_theme->set_icon_font(icon_font);
    light_theme->set_large_icon_font(large_icon_font);

    // dark theme
    auto dark_theme = new LvglTheme("dark");
    dark_theme->set_background_color(lv_color_hex(0x000000));
    dark_theme->set_text_color(lv_color_hex(0xFFFFFF));
    dark_theme->set_chat_background_color(lv_color_hex(0x1F1F1F));
    dark_theme->set_user_bubble_color(lv_color_hex(0x00FF00));
    dark_theme->set_assistant_bubble_color(lv_color_hex(0x222222));
    dark_theme->set_system_bubble_color(lv_color_hex(0x000000));
    dark_theme->set_system_text_color(lv_color_hex(0xFFFFFF));
    dark_theme->set_border_color(lv_color_hex(0xFFFFFF));
    dark_theme->set_low_battery_color(lv_color_hex(0xFF0000));
    dark_theme->set_text_font(text_font);
    dark_theme->set_icon_font(icon_font);
    dark_theme->set_large_icon_font(large_icon_font);

    auto& theme_manager = LvglThemeManager::GetInstance();
    theme_manager.RegisterTheme("light", light_theme);
    theme_manager.RegisterTheme("dark", dark_theme);
}

DualLcdDisplay::DualLcdDisplay(esp_lcd_panel_io_handle_t panel0_io, esp_lcd_panel_handle_t panel0,
                               esp_lcd_panel_io_handle_t panel1_io, esp_lcd_panel_handle_t panel1,
                               int width, int height)
    : panel0_io_(panel0_io), panel0_(panel0), panel1_io_(panel1_io), panel1_(panel1) {
    width_ = width;
    height_ = height;

    // Initialize LCD themes
    InitializeLcdThemes();

    // Load theme from settings
    Settings settings("display", false);
    std::string theme_name = settings.GetString("theme", "dark");
    current_theme_ = LvglThemeManager::GetInstance().GetTheme(theme_name);

#if 0
    // add
    // Create a timer to hide the preview image
    esp_timer_create_args_t preview_timer_args = {
        .callback =
            [](void* arg) {
                LcdDisplay* display = static_cast<LcdDisplay*>(arg);
                display->SetPreviewImage(nullptr);
            },
        .arg = this,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "preview_timer",
        .skip_unhandled_events = false,
    };
    esp_timer_create(&preview_timer_args, &preview_timer_);
#endif
}

bool DualLcdDisplay::Lock(int timeout_ms) { return lvgl_port_lock(timeout_ms); }

void DualLcdDisplay::Unlock() { lvgl_port_unlock(); }

DualLcdDisplay::~DualLcdDisplay() {
    // SetPreviewImage(nullptr);

    // Clean up GIF controller
    if (gif_controller_) {
        gif_controller_->Stop();
        gif_controller_.reset();
    }

    if (preview_timer_ != nullptr) {
        esp_timer_stop(preview_timer_);
        esp_timer_delete(preview_timer_);
    }

    if (preview_image_ != nullptr) {
        lv_obj_del(preview_image_);
    }
    if (chat_message_label_ != nullptr) {
        lv_obj_del(chat_message_label_);
    }
    if (emoji_label_ != nullptr) {
        lv_obj_del(emoji_label_);
    }
    if (emoji_image_ != nullptr) {
        lv_obj_del(emoji_image_);
    }
    if (emoji_box_ != nullptr) {
        lv_obj_del(emoji_box_);
    }
    if (content_ != nullptr) {
        lv_obj_del(content_);
    }
    if (bottom_bar_ != nullptr) {
        lv_obj_del(bottom_bar_);
    }
    if (status_bar_ != nullptr) {
        lv_obj_del(status_bar_);
    }
    if (top_bar_ != nullptr) {
        lv_obj_del(top_bar_);
    }
    if (side_bar_ != nullptr) {
        lv_obj_del(side_bar_);
    }
    if (container_ != nullptr) {
        lv_obj_del(container_);
    }
    if (display_ != nullptr) {
        lv_display_delete(display_);
    }

    if (panel0_ != nullptr) {
        esp_lcd_panel_del(panel0_);
    }
    if (panel0_io_ != nullptr) {
        esp_lcd_panel_io_del(panel0_io_);
    }

    if (panel1_ != nullptr) {
        esp_lcd_panel_del(panel1_);
    }
    if (panel1_io_ != nullptr) {
        esp_lcd_panel_io_del(panel1_io_);
    }
}

SpiDualLcdDisplay::SpiDualLcdDisplay(esp_lcd_panel_io_handle_t panel0_io,
                                     esp_lcd_panel_handle_t panel0,
                                     esp_lcd_panel_io_handle_t panel1_io,
                                     esp_lcd_panel_handle_t panel1, int width, int height,
                                     int offset_x, int offset_y, bool mirror_x, bool mirror_y,
                                     bool swap_xy)
    : DualLcdDisplay(panel0_io, panel0, panel1_io, panel1, width, height) {
    // draw white
    // std::vector<uint16_t> buffer(width_, 0xFFFF);
    std::vector<uint16_t> buffer(width_, 0x1212);
    for (int y = 0; y < height_; y++) {
        esp_lcd_panel_draw_bitmap(panel0_, 0, y, width_, y + 1, buffer.data());
        esp_lcd_panel_draw_bitmap(panel1_, 0, y, width_, y + 1, buffer.data());
    }

    // Set the display to on
    ESP_LOGI(TAG, "Turning display on");
    {
        esp_err_t __err = esp_lcd_panel_disp_on_off(panel0_, true);
        if (__err == ESP_ERR_NOT_SUPPORTED) {
            ESP_LOGW(TAG, "Panel does not support disp_on_off; assuming ON");
        } else {
            ESP_ERROR_CHECK(__err);
        }
        __err = esp_lcd_panel_disp_on_off(panel1_, true);
        if (__err == ESP_ERR_NOT_SUPPORTED) {
            ESP_LOGW(TAG, "Panel does not support disp_on_off; assuming ON");
        } else {
            ESP_ERROR_CHECK(__err);
        }
    }

    ESP_LOGI(TAG, "Initialize LVGL library");

    static std::once_flag lvgl_once_flag;
    std::call_once(lvgl_once_flag, []() {
        lv_init();

#if CONFIG_SPIRAM
        // lv image cache, currently only PNG is supported
        size_t psram_size_mb = esp_psram_get_size() / 1024 / 1024;
        if (psram_size_mb >= 8) {
            lv_image_cache_resize(2 * 1024 * 1024, true);
            ESP_LOGI(TAG, "Use 2MB of PSRAM for image cache");
        } else if (psram_size_mb >= 2) {
            lv_image_cache_resize(512 * 1024, true);
            ESP_LOGI(TAG, "Use 512KB of PSRAM for image cache");
        }
#endif

        ESP_LOGI(TAG, "Initialize LVGL port");
        lvgl_port_cfg_t port_cfg = ESP_LVGL_PORT_INIT_CONFIG();
        port_cfg.task_priority = 1;
#if CONFIG_SOC_CPU_CORES_NUM > 1
        port_cfg.task_affinity = 1;
#endif
        lvgl_port_init(&port_cfg);
    });

    ESP_LOGI(TAG, "Adding LCD display");

    lvgl_port_display_cfg_t display_cfg = {};
    display_cfg.io_handle = panel0_io_;
    display_cfg.panel_handle = panel0_;
    display_cfg.control_handle = nullptr;
    display_cfg.buffer_size = static_cast<uint32_t>(width_ * 20);
    display_cfg.double_buffer = false;
    display_cfg.trans_size = 0;
    display_cfg.hres = static_cast<uint32_t>(width_);
    display_cfg.vres = static_cast<uint32_t>(height_);
    display_cfg.monochrome = false;
    display_cfg.rotation.swap_xy = swap_xy;
    display_cfg.rotation.mirror_x = mirror_x;
    display_cfg.rotation.mirror_y = mirror_y;
    display_cfg.color_format = LV_COLOR_FORMAT_RGB565;
    display_cfg.flags.buff_dma = 1;
    display_cfg.flags.buff_spiram = 0;
    display_cfg.flags.sw_rotate = 0;
    display_cfg.flags.swap_bytes = 1;
    display_cfg.flags.full_refresh = 0;
    display_cfg.flags.direct_mode = 0;

    displays_[0] = lvgl_port_add_disp(&display_cfg);
    if (displays_[0] == nullptr) {
        ESP_LOGE(TAG, "Failed to add display");
        return;
    }

    display_cfg.io_handle = panel1_io;
    display_cfg.panel_handle = panel1_;

    displays_[1] = lvgl_port_add_disp(&display_cfg);
    if (displays_[1] == nullptr) {
        ESP_LOGE(TAG, "Failed to add display");
        return;
    }

    if (offset_x != 0 || offset_y != 0) {
        lv_display_set_offset(displays_[0], offset_x, offset_y);
        lv_display_set_offset(displays_[1], offset_x, offset_y);
    }
}

CubeDisplay::CubeDisplay(esp_lcd_panel_io_handle_t panel0_io, esp_lcd_panel_handle_t panel0,
                         esp_lcd_panel_io_handle_t panel1_io, esp_lcd_panel_handle_t panel1)
    : SpiDualLcdDisplay(panel0_io, panel0, panel1_io, panel1, BSP_LCD_H_RES, BSP_LCD_V_RES, 0, 0,
                        HW_LCD_BASE_MIRROR_X, HW_LCD_BASE_MIRROR_Y, HW_LCD_BASE_SWAP_XY) {}

CubeDisplay::~CubeDisplay() {
    for (auto& screen : screens_) {
        if (screen != nullptr) {
            lv_obj_del(screen);
            screen = nullptr;
        }
    }
}

void CubeDisplay::SetEmotion(const char* emotion) {
    ESP_LOGI(TAG, "emotion:  %s", emotion);
    if (!player_) {
        return;
    }
    using Param = std::tuple<std::string, bool, int>;
    static const std::unordered_map<std::string, Param> emotion_map = {
        {"happy", {"happy", true, 25}},         {"laughing", {"happy", true, 25}},
        {"funny", {"happy", true, 25}},         {"sad", {"sad", true, 25}},
        {"angry", {"angry", true, 25}},         {"crying", {"sad", true, 25}},
        {"loving", {"love", true, 25}},         {"embarrassed", {"dizzy", true, 25}},
        {"surprised", {"surprised", true, 25}}, {"shocked", {"surprised", true, 25}},
        {"thinking", {"thinking", true, 25}},   {"winking", {"wink", true, 5}},
        {"cool", {"starry", true, 25}},         {"relaxed", {"zoning_out", true, 25}},
        {"delicious", {"playful", true, 25}},   {"kiss", {"clingy", true, 25}},
        {"confident", {"smug", true, 25}},      {"sleepy", {"sleepy", true, 25}},
        {"silly", {"starry", true, 25}},        {"confused", {"confused", true, 25}},
    };
    auto it = emotion_map.find(emotion);
    DisplayLockGuard lock(this);
    if (it != emotion_map.end()) {
        const auto& [eaf, repeat, fps] = it->second;
        player_->Play(eaf);
    } else if (strcmp(emotion, "neutral") == 0) {
        ShowStatus();
    }
}

void UpdateTimeFromRTC(SystemBus& bus);

void CubeDisplay::SetupUI() {
    // Prevent duplicate calls - if already called, return early
    if (setup_ui_called_) {
        ESP_LOGW(TAG, "SetupUI() called multiple times, skipping duplicate call");
        return;
    }
    Display::SetupUI();  // Mark SetupUI as called

    DisplayLockGuard lock(this);

    LvglTheme* lvgl_theme = static_cast<LvglTheme*>(current_theme_);
    auto text_font = lvgl_theme->text_font()->font();
    // auto icon_font = lvgl_theme->icon_font()->font();
    // auto large_icon_font = lvgl_theme->large_icon_font()->font();

    for (int i = 0; i < kNumDisplays_; i++) {
        screens_[i] = lv_display_get_screen_active(displays_[i]);
        auto screen = screens_[i];
        // lv_obj_set_size(screens_[i], 128, 128);
        lv_obj_set_style_pad_all(screen, 0, 0);
        lv_obj_set_style_text_font(screen, text_font, 0);
        lv_obj_set_style_text_color(screen, lvgl_theme->text_color(), 0);
        lv_obj_set_style_bg_color(screen, lvgl_theme->background_color(), 0);
    }

    auto emoji_player = std::make_unique<anim::EmojiPlayer>(screens_);
    player_ = std::make_unique<anim::AnimationScheduler>(std::move(emoji_player));

    player_->Play("loading");

    bus_ = std::make_unique<SystemBus>();
    left_ = std::make_unique<LeftScreenView>(screens_[0], lvgl_theme);
    right_ = std::make_unique<RightScreenView>(screens_[1], lvgl_theme);
    bus_->subscribe([&](const SystemStatus& s) {
        left_->Update(s);

        if (Application::GetInstance().HasServerTime()) {
            right_->UpdateTime(s.hour, s.min);
        }
    });

#if 0
    lv_timer_create(
        [](lv_timer_t* timer) {
            auto* self = static_cast<CubeDisplay*>(lv_timer_get_user_data(timer));
        },
        2000, this);
#endif
}

void CubeDisplay::SetStatus(const char* status) {
    ESP_LOGI(TAG, "SetStatus %s", status);
    if (player_) {
        DisplayLockGuard lock(this);
        ShowStatus();
    }
}

void UpdateTimeFromRTC(SystemBus& bus) {
    time_t now;
    struct tm t;

    time(&now);
    localtime_r(&now, &t);

    bus.setTime(t.tm_hour, t.tm_min);
}

// execute every 1s
void CubeDisplay::UpdateStatusBar(bool update_all) {
    (void)update_all;
    auto& board = Board::GetInstance();
    int battery_level;
    bool charging, discharging;
    auto status = bus_->get();

    DisplayLockGuard lock(this);
    if (board.GetBatteryLevel(battery_level, charging, discharging)) {
        // is power good
        if (status.power_connected != !discharging) {
            bus_->setPowerConnected(!discharging);
        }

        // battery level
        if (is_charging_ != charging) {
            is_charging_ = charging;
            if (is_charging_) {  // start charging
                player_->Play("charging", false);
                left_->StartCharging(battery_level);
            } else {  // stop charging
                left_->StopCharging(battery_level);
            }
        } else if (charging) {
            left_->UpdateStateOfCharge(battery_level);
        } else {
            bus_->setBattery(battery_level);
        }

        // low_voltage
        if (discharging) {
            UpdateLowBatteryState(battery_level, is_low_voltage_);
        } else {
            is_low_voltage_ = false;
        }
    }

    // if (status.wifi != is_wifi_connected) {
    //     bus_->setWifi(is_wifi_connected);
    // }

    auto wifi_icon = board.GetNetworkStateIcon();
    bus_->setWifi(wifi_icon);

    auto& app = Application::GetInstance();
    if (app.HasServerTime()) {
        UpdateTimeFromRTC(*bus_);
    }

#if ENABLE_DEBUG_CHARGE_MODE
    ShowDebugChargeInfo();
#endif
    auto device_status = app.GetDeviceState();
    auto wifi_configuring = device_status == kDeviceStateWifiConfiguring;
    if (wifi_configuring) {
        player_->Play("recording");
    }

    bus_->setBluetooth(wifi_configuring);
}

void CubeDisplay::ShowNotification(const char* notification, int duration_ms) {
    ESP_LOGI(TAG, "ShowNotification: %s", notification);
}

void CubeDisplay::ShowNotification(const std::string& notification, int duration_ms) {
    ShowNotification(notification.c_str(), duration_ms);
}

void CubeDisplay::SetChatMessage(const char* role, const char* content) {
    ESP_LOGI(TAG, "Role:%s", role);
    ESP_LOGI(TAG, "     %s", content);
}

void CubeDisplay::ShowQrCode(const std::string& data) {
    DisplayLockGuard lock(this);
    if (qr_page_ == nullptr) {
        qr_page_ = lv_obj_create(screens_[1]);
#if 1
        lv_obj_set_size(qr_page_, LV_PCT(100), LV_PCT(100));
        // lv_obj_set_flex_flow(qr_page_, LV_FLEX_FLOW_COLUMN);

        lv_obj_set_flex_align(qr_page_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                              LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_bg_opa(qr_page_, LV_OPA_TRANSP, 0);
        lv_obj_set_style_pad_all(qr_page_, 0, 0);
        lv_obj_set_style_border_width(qr_page_, 0, 0);
        lv_obj_set_style_outline_width(qr_page_, 0, 0);
#endif
    }
    if (qr_ == nullptr) {
        qr_ = std::make_unique<QRLimitedView>(qr_page_);
    }

    qr_->Show(data);
    SetVisible(Page::QR_CODE, true);
#if 0
    if (qr_label_ == nullptr) {
        qr_label_ = lv_label_create(qr_page_);
    }
    lv_label_set_text(qr_label_, "扫码激活设备");
#endif
}

void CubeDisplay::ShowStatus() {
    auto visable = false;  // show status bar only not speaking or listening
    auto& app = Application::GetInstance();
    auto device_state = app.GetDeviceState();
    switch (device_state) {
        case kDeviceStateSpeaking: {
            player_->Play("speaking");
            visable = false;
            break;
        }
        case kDeviceStateListening: {
            player_->Play("listening");
            visable = false;
            break;
        }
        case kDeviceStateWifiConfiguring: {
            player_->Play("recording");
            visable = true;
            break;
        }
        default: {
            player_->Play("idle");
            visable = true;
            break;
        }
    }
    DisplayLockGuard lock(this);
    left_->setVisible(visable);
    right_->setVisible(visable);
    if (device_state == kDeviceStateListening || device_state == kDeviceStateSpeaking) {
        PowerManager::PauseBatteryUpdate();
    } else {
        PowerManager::ResumeBatteryUpdate();
    }
}

#if ENABLE_DEBUG_CHARGE_MODE
void CubeDisplay::ShowDebugChargeInfo(void) {
    auto& board = Board::GetInstance();
    auto& smart_charger = SmartCharger::GetInstance();
    auto& battery_gauge = BatteryGauge::GetInstance();

    auto voltage = battery_gauge.GetVoltage();

    auto current = battery_gauge.GetCurrent();
    auto state_of_charge = battery_gauge.GetStateOfCharge();
    int battery_level;
    bool charging, discharging;
    board.GetBatteryLevel(battery_level, charging, discharging);

    LvglTheme* lvgl_theme = static_cast<LvglTheme*>(current_theme_);
    auto text_font = lvgl_theme->text_font()->font();

    DisplayLockGuard lock(this);

    if (debug_label_ == nullptr) {
        if (debug_page_ == nullptr) {
            debug_page_ = lv_obj_create(screens_[1]);
            lv_obj_set_size(debug_page_, LV_PCT(100), LV_PCT(100));
            lv_obj_set_style_text_font(debug_page_, text_font, 0);
            lv_obj_set_style_text_color(debug_page_, lvgl_theme->text_color(), 0);
            lv_obj_set_style_bg_color(debug_page_, lvgl_theme->background_color(), 0);
            lv_obj_set_style_border_width(debug_page_, 0, 0);
            lv_obj_set_style_outline_width(debug_page_, 0, 0);
            lv_obj_set_style_pad_all(debug_page_, 0, 0);
        }
        debug_label_ = lv_label_create(debug_page_);
        lv_obj_add_flag(debug_page_, LV_OBJ_FLAG_HIDDEN);
    }

    auto status0 = smart_charger.GetStatus0();
    auto status2 = smart_charger.GetStatus2();
    char buf[50];

    snprintf(buf, sizeof(buf), "s0:%02X, s2:%02X\n v:%d i:%d\nlevel: %d\nraw: %d", status0, status2,
             voltage, current, battery_level, state_of_charge);

    lv_label_set_text(debug_label_, buf);
    lv_obj_center(debug_label_);
}
#endif

void CubeDisplay::SetVisible(Page page, bool v) {
    lv_obj_t* obj = nullptr;
    switch (page) {
        case Page::DEBUG: {
            obj = debug_page_;
            break;
        }
        case Page::QR_CODE: {
            obj = qr_page_;
            break;
        }
        default: {
            break;
        }
    }
    if (obj) {
        DisplayLockGuard lock(this);
        if (v) {
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

void CubeShowQrCode(const std::string& data) {
    ESP_LOGI(TAG, "%s: %s", __func__, data.c_str());
    auto display = static_cast<CubeDisplay*>(Board::GetInstance().GetDisplay());
    display->ShowQrCode(data);
}

void CubeHideQrCode(void) {
    auto display = static_cast<CubeDisplay*>(Board::GetInstance().GetDisplay());
    display->SetVisible(CubeDisplay::Page::QR_CODE, false);
}

static void UpdateLowBatteryState(int battery_level, bool& is_low_voltage) {
    // 滞回阈值
    constexpr int kBatteryLowEnter = 18;  // 进入低电量
    constexpr int kBatteryLowExit = 22;   // 退出低电量

    auto prev_state = is_low_voltage;

    if (!is_low_voltage && battery_level <= kBatteryLowEnter) {
        is_low_voltage = true;
    } else if (is_low_voltage && battery_level >= kBatteryLowExit) {
        is_low_voltage = false;
    }

    if (prev_state != is_low_voltage && is_low_voltage) {
        Application::GetInstance().Schedule(
            []() { Application::GetInstance().PlaySound(Lang::Sounds::OGG_LOW_BATTERY); });
    }
}
