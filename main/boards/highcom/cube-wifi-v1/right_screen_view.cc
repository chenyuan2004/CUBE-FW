#include "right_screen_view.h"

RightScreenView::RightScreenView(lv_obj_t* root, LvglTheme* theme)
    : root_(lv_obj_create(root)), theme_(theme) {
    lv_obj_set_size(root_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(root_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_text_font(root_, theme_->text_font()->font(), 0);

    // 可选：控制对齐方式
    lv_obj_set_flex_align(root_,
                          LV_FLEX_ALIGN_START,   // 主轴（垂直）起点
                          LV_FLEX_ALIGN_CENTER,  // 交叉轴（水平方向居中）
                          LV_FLEX_ALIGN_START);
    lv_obj_set_style_bg_opa(root_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_all(root_, 0, 0);
    lv_obj_set_style_border_width(root_, 0, 0);
    lv_obj_set_style_outline_width(root_, 0, 0);
    // lv_obj_move_foreground(root_);

    // 时间
    time_label_ = lv_label_create(root_);
    lv_obj_set_width(time_label_, LV_PCT(100));
    lv_obj_set_style_bg_color(time_label_, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(time_label_, LV_OPA_20, 0);
    lv_obj_set_style_text_align(time_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(time_label_, lv_color_hex(0xE0E0E0), 0);
    lv_obj_set_style_translate_y(time_label_, 4, 0);  // align to left screen status bar
    lv_label_set_text(time_label_, "");
}

void RightScreenView::UpdateTime(int hour, int min) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", hour, min);
    lv_label_set_text(time_label_, buf);
}

void RightScreenView::setVisible(bool v) {
    if (v) {
        lv_obj_clear_flag(root_, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(root_, LV_OBJ_FLAG_HIDDEN);
    }
}
