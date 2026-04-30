#pragma once
#include "lvgl.h"
#include "lvgl_theme.h"

class RightScreenView {
public:
    RightScreenView(lv_obj_t* root, LvglTheme* theme);
    void UpdateTime(int hour, int min);
    void setVisible(bool v);

private:
    lv_obj_t* root_;
    LvglTheme* theme_;
    lv_obj_t* time_label_;
};
