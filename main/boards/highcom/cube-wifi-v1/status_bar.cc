#include "status_bar.h"
#include <algorithm>
#include <memory>
#include "font_awesome.h"

class StatusBar::Icon {
public:
    Icon(lv_obj_t* parent, const char* symbol) {
        label_ = lv_label_create(parent);
        // lv_obj_set_style_text_font(label_, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(label_, lv_color_hex(0xE0E0E0), 0);  // 柔和白
        lv_label_set_text(label_, symbol);
        lv_obj_add_flag(label_, LV_OBJ_FLAG_HIDDEN);
    }

    ~Icon() {
        if (label_ != nullptr) {
            lv_obj_del(label_);
            label_ = nullptr;
        }
    }

    void setSymbol(const char* symbol) { lv_label_set_text(label_, symbol); }

    void setVisible(bool v) {
        if (v) {
            lv_obj_clear_flag(label_, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(label_, LV_OBJ_FLAG_HIDDEN);
        }
    }

    lv_obj_t* raw() { return label_; }

private:
    lv_obj_t* label_ = nullptr;
};

StatusBar::StatusBar(lv_obj_t* parent, LvglTheme* theme)
    : bar_(lv_obj_create(parent)),
      theme_(theme),
      wifi_(std::make_unique<Icon>(bar_, FONT_AWESOME_SIGNAL_OFF)),
      battery_(std::make_unique<Icon>(bar_, LV_SYMBOL_BATTERY_EMPTY)),
      bluetooth_(std::make_unique<Icon>(bar_, LV_SYMBOL_BLUETOOTH)),
      power_connected_(std::make_unique<Icon>(bar_, LV_SYMBOL_CHARGE)) {
    // 尺寸 + 顶部居中
    lv_obj_set_size(bar_, lv_pct(100), 24);
    lv_obj_set_style_text_font(bar_, theme_->icon_font()->font(), 0);
    // lv_obj_align(bar_, LV_ALIGN_TOP_MID, 0, 0);

    // 半透明背景
    lv_obj_set_style_bg_color(bar_, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(bar_, LV_OPA_20, 0);
    lv_obj_set_style_radius(bar_, 6, 0);

    lv_obj_set_style_border_width(bar_, 0, 0);

    // Flex布局
    lv_obj_set_layout(bar_, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(bar_, LV_FLEX_FLOW_ROW);

    lv_obj_set_flex_align(bar_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_set_style_pad_column(bar_, 6, 0);
    wifi_->setVisible(true);
}

StatusBar::~StatusBar() {
    // 删除整个 UI 树（LVGL 会递归删除子节点）
    if (bar_) {
        lv_obj_del(bar_);
        bar_ = nullptr;
    }
}

void StatusBar::UpdateWifi(const char* icon) { wifi_->setSymbol(icon); }
void StatusBar::UpdatePowerConnected(bool v) { power_connected_->setVisible(v); }
void StatusBar::UpdateBluetooth(bool v) { bluetooth_->setVisible(v); }

void StatusBar::UpdateBattery(int battery_level) {
    if (battery_level > 0) {
        const char* levels[] = {
            LV_SYMBOL_BATTERY_EMPTY,  // 0-19%
            LV_SYMBOL_BATTERY_1,      // 20-39%
            LV_SYMBOL_BATTERY_2,      // 40-59%
            LV_SYMBOL_BATTERY_3,      // 60-79%
            LV_SYMBOL_BATTERY_FULL,   // 80-99%
            LV_SYMBOL_BATTERY_FULL,   // 100%
        };
        auto icon = levels[battery_level / 20];
        battery_->setSymbol(icon);
        battery_->setVisible(true);
    } else {
        battery_->setVisible(false);
    }
}

lv_obj_t* StatusBar::raw() { return bar_; }
