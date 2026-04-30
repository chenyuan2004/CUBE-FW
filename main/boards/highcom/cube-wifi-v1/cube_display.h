#pragma once

#include "esp_err.h"
#include "esp_lcd_st7735.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "display/lcd_display.h"
#include "lvgl_display.h"

#include "hw_multi.h"
#include "emoji_player.h"
#include "qr_limited_view.h"

#include "status_bar.h"
#include "system_bus.h"
#include "left_screen_view.h"
#include "right_screen_view.h"

class DualLcdDisplay : public LvglDisplay {
protected:
    static constexpr int kNumDisplays_{2};
    esp_lcd_panel_io_handle_t panel0_io_{nullptr};
    esp_lcd_panel_handle_t panel0_{nullptr};
    esp_lcd_panel_io_handle_t panel1_io_{nullptr};
    esp_lcd_panel_handle_t panel1_{nullptr};
    lv_display_t* displays_[kNumDisplays_]{nullptr};

    lv_draw_buf_t draw_buf_;
    lv_obj_t* top_bar_{nullptr};
    lv_obj_t* status_bar_{nullptr};
    lv_obj_t* content_{nullptr};
    lv_obj_t* container_{nullptr};
    lv_obj_t* side_bar_{nullptr};
    lv_obj_t* bottom_bar_{nullptr};
    lv_obj_t* preview_image_{nullptr};
    lv_obj_t* emoji_label_{nullptr};
    lv_obj_t* emoji_image_{nullptr};
    std::unique_ptr<LvglGif> gif_controller_{nullptr};
    lv_obj_t* emoji_box_{nullptr};
    lv_obj_t* chat_message_label_{nullptr};
    esp_timer_handle_t preview_timer_{nullptr};
    std::unique_ptr<LvglImage> preview_image_cached_{nullptr};
    bool hide_subtitle_{false};  // Control whether to hide chat messages/subtitles

    void InitializeLcdThemes();
    virtual bool Lock(int timeout_ms = 0) override;
    virtual void Unlock() override;

public:
    lv_obj_t* anims_[kNumDisplays_];

protected:
    // Add protected constructor
    DualLcdDisplay(esp_lcd_panel_io_handle_t panel0_io, esp_lcd_panel_handle_t panel0,
                   esp_lcd_panel_io_handle_t panel1_io, esp_lcd_panel_handle_t panel1, int width,
                   int height);

public:
    ~DualLcdDisplay();
};

class SpiDualLcdDisplay : public DualLcdDisplay {
public:
    SpiDualLcdDisplay(esp_lcd_panel_io_handle_t panel0_io, esp_lcd_panel_handle_t panel0,
                      esp_lcd_panel_io_handle_t panel1_io, esp_lcd_panel_handle_t panel1, int width,
                      int height, int offset_x, int offset_y, bool mirror_x, bool mirror_y,
                      bool swap_xy);
};

class CubeDisplay : public SpiDualLcdDisplay {
private:
    lv_obj_t* screens_[kNumDisplays_]{};
    lv_obj_t* qr_page_{};
    lv_obj_t* qr_label_{};
    lv_obj_t* debug_page_{};
    lv_obj_t* debug_label_{nullptr};
    std::unique_ptr<anim::AnimationScheduler> player_{};
    std::unique_ptr<QRLimitedView> qr_{};
    std::unique_ptr<SystemBus> bus_{};
    std::unique_ptr<LeftScreenView> left_{};
    std::unique_ptr<RightScreenView> right_{};
    bool is_charging_{};
    bool is_low_voltage_{};
    void ShowStatus();
#if ENABLE_DEBUG_CHARGE_MODE
    void ShowDebugChargeInfo();
#endif

public:
    enum class Page {
        ANIM,
        QR_CODE,
        DEBUG,
    };

    CubeDisplay(esp_lcd_panel_io_handle_t panel0_io, esp_lcd_panel_handle_t panel0,
                esp_lcd_panel_io_handle_t panel1_io, esp_lcd_panel_handle_t panel1);
    ~CubeDisplay();
    void SetEmotion(const char* emotion) override;
    void SetupUI() override;
    void SetStatus(const char* status) override;
    void UpdateStatusBar(bool update_all = false) override;
    void SetChatMessage(const char* role, const char* content) override;
    void ShowNotification(const char* notification, int duration_ms = 3000) override;
    void ShowNotification(const std::string& notification, int duration_ms = 3000) override;
    void ShowQrCode(const std::string& data);
    void SetVisible(Page page, bool v);
};
