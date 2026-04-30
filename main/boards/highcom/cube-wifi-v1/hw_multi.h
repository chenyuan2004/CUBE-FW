/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <stddef.h>
#include "driver/gpio.h"
#include "esp_err.h"
#include "config.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_io.h"

// #include "esp_lv_adapter_display.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    esp_lcd_panel_handle_t panel;
    esp_lcd_panel_io_handle_t panel_io;
} hw_multi_panel_t;

esp_err_t hw_multi_lcd_init(hw_multi_panel_t* out_panels, size_t panel_slots, size_t* out_count);

#ifdef __cplusplus
}
#endif