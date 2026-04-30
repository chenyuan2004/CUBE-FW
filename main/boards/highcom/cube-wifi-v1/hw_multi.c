/*
 * SPDX-FileCopyrightText: 2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "hw_multi.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_lcd_st7735.h"
#include "esp_log.h"

static const char* TAG = "hw_multi";

/* LCD SPI Configuration */
#define HW_LCD_SPI_NUM (SPI2_HOST)                // SPI host to use
#define HW_LCD_PIXEL_CLOCK_HZ (40 * 1000 * 1000)  // SPI clock frequency (40MHz)
#define HW_LCD_COLOR_SPACE (LCD_RGB_ELEMENT_ORDER_BGR)
#define HW_LCD_BITS_PER_PIXEL (16)  // Pixel bit width (RGB565 format)
#define HW_LCD_CMD_BITS (8)         // Command bit width
#define HW_LCD_PARAM_BITS (8)       // Parameter bit width
#define HW_LCD_MAX_TRANSFER_SZ (BSP_LCD_H_RES * 16 * sizeof(uint16_t))  // TIP: 过大会停机
#define LCD_BL_ON_LEVEL (1)  // Backlight on level (1=high level, 0=low level)

static st7735_lcd_init_cmd_t st7735_init_cmds[] = {
    // Rcmd1 // Software reset, 150 ms delay
    {ST7735_SLPOUT, NULL, 0, 120},                          // Out of sleep mode, 255 ms delay
    {ST7735_FRMCTR1, (uint8_t[]){0x02, 0x35, 0x36}, 3, 0},  // Frame rate ctrl - normal mode
    {ST7735_FRMCTR2, (uint8_t[]){0x02, 0x35, 0x36}, 3, 0},  // Frame rate control - idle mode
    {ST7735_FRMCTR3, (uint8_t[]){0x02, 0x35, 0x36, 0x02, 0x35, 0x36}, 6,
     0},                                                   // Frame rate ctrl - partial mode
    {ST7735_INVCTR, (uint8_t[]){0x00}, 1, 0},              // Display inversion ctrl
    {ST7735_PWCTR1, (uint8_t[]){0xA2, 0x02, 0x84}, 3, 0},  // Power control
    {ST7735_PWCTR2, (uint8_t[]){0xC5}, 1, 0},              // Power control
    {ST7735_PWCTR3, (uint8_t[]){0x0D, 0x00}, 2, 0},        // Power control
    {ST7735_PWCTR4, (uint8_t[]){0x8A, 0x2A}, 2, 0},        // Power control
    {ST7735_PWCTR5, (uint8_t[]){0x8D, 0xEE}, 2, 0},        // Power control
    {ST7735_VMCTR1, (uint8_t[]){0x02}, 1, 0},              // Power control
    {ST7735_GMCTRP1,
     (uint8_t[]){0x12, 0x1c, 0x10, 0x18, 0x33, 0x2c, 0x25, 0x28, 0x28, 0x27, 0x2f, 0x3c, 0x00, 0x03,
                 0x03, 0x10},
     16, 0},  // Positive Gamma
    {ST7735_GMCTRN1,
     (uint8_t[]){0x12, 0x1c, 0x10, 0x18, 0x2d, 0x28, 0x23, 0x28, 0x28, 0x26, 0x2f, 0x3b, 0x00, 0x03,
                 0x03, 0x10},
     16, 0},  // Negative Gamma
    {ST7735_COLMOD, (uint8_t[]){0x05}, 1, 0},
    {ST7735_MADCTL, (uint8_t[]){0xC8}, 1, 0},  // Normal display on, no args, w/delay 10 ms delay
};

static bool s_bus_initialized;

static void lcd_fill_screen(esp_lcd_panel_handle_t panel_handle, uint16_t color);

esp_err_t hw_multi_lcd_init(hw_multi_panel_t* out_panels, size_t panel_slots, size_t* out_count) {
    ESP_RETURN_ON_FALSE(out_panels, ESP_ERR_INVALID_ARG, TAG, "out_panels is NULL");
    ESP_RETURN_ON_FALSE(panel_slots >= HW_MULTI_DISPLAY_COUNT, ESP_ERR_INVALID_ARG, TAG,
                        "not enough panel slots");

    esp_err_t ret = ESP_OK;
    bool bus_initialized_in_call = false;
    size_t created_panels = 0;

    // Initialize SPI bus
    if (!s_bus_initialized) {
        const spi_bus_config_t buscfg = {
            .sclk_io_num = BSP_LCD_SCLK,
            .mosi_io_num = BSP_LCD_MOSI,
            .miso_io_num = GPIO_NUM_NC,
            .quadwp_io_num = GPIO_NUM_NC,
            .quadhd_io_num = GPIO_NUM_NC,
            .max_transfer_sz = HW_LCD_MAX_TRANSFER_SZ,
        };
        ret = spi_bus_initialize(HW_LCD_SPI_NUM, &buscfg, SPI_DMA_CH_AUTO);
        ESP_GOTO_ON_ERROR(ret, cleanup, TAG, "spi_bus_initialize failed");
        s_bus_initialized = true;
        bus_initialized_in_call = true;
        ESP_LOGI(TAG, "SPI bus initialized");
    }
    const gpio_num_t bl_pins[HW_MULTI_DISPLAY_COUNT] = {
        BSP_LCD_BL_0,
        BSP_LCD_BL_1,
    };
    // Initialize backlight pin
    const gpio_config_t bl_cfg = {
        .pin_bit_mask = (1ULL << BSP_LCD_BL_0) | (1ULL << BSP_LCD_BL_1),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ret = gpio_config(&bl_cfg);
    ESP_GOTO_ON_ERROR(ret, cleanup, TAG, "Failed to configure backlight GPIO");

    const gpio_num_t cs_pins[HW_MULTI_DISPLAY_COUNT] = {
        BSP_LCD_CS_0,
        BSP_LCD_CS_1,
    };

    const gpio_num_t dc_pins[HW_MULTI_DISPLAY_COUNT] = {
        BSP_LCD_DC_0,
        BSP_LCD_DC_1,
    };

    for (size_t i = 0; i < HW_MULTI_DISPLAY_COUNT; ++i) {
        esp_lcd_panel_io_handle_t io_handle = NULL;
        esp_lcd_panel_handle_t panel_handle = NULL;

        gpio_set_level(bl_pins[i], !LCD_BL_ON_LEVEL);

        esp_lcd_panel_io_spi_config_t io_config = {
            .dc_gpio_num = dc_pins[i],
            .cs_gpio_num = cs_pins[i],
            .pclk_hz = HW_LCD_PIXEL_CLOCK_HZ,
            .lcd_cmd_bits = HW_LCD_CMD_BITS,
            .lcd_param_bits = HW_LCD_PARAM_BITS,
            .spi_mode = 0,
            .trans_queue_depth = 10,
        };
        ret = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_config, &io_handle);
        ESP_GOTO_ON_ERROR(ret, cleanup, TAG, "esp_lcd_new_panel_io_spi failed for display %d",
                          (int)i);

        st7735_vendor_config_t vendor_config = {
            .init_cmds = st7735_init_cmds,
            .init_cmds_size = sizeof(st7735_init_cmds) / sizeof(st7735_lcd_init_cmd_t),
        };

        const esp_lcd_panel_dev_config_t panel_config = {
            .reset_gpio_num = BSP_LCD_RST,
            .rgb_ele_order = HW_LCD_COLOR_SPACE,
            // .color_space = HW_LCD_COLOR_SPACE,
            .bits_per_pixel = HW_LCD_BITS_PER_PIXEL,
            .vendor_config = &vendor_config,
        };
        ret = esp_lcd_new_panel_st7735(io_handle, &panel_config, &panel_handle);
        if (ret != ESP_OK) {
            esp_lcd_panel_io_del(io_handle);
            ESP_GOTO_ON_ERROR(ret, cleanup, TAG,
                              "Failed to install GC9A01 panel driver for display %d", (int)i);
        }

        ESP_GOTO_ON_ERROR(esp_lcd_panel_reset(panel_handle), cleanup, TAG, "Panel reset failed");
        ESP_GOTO_ON_ERROR(esp_lcd_panel_init(panel_handle), cleanup, TAG, "Panel init failed");
        ESP_GOTO_ON_ERROR(esp_lcd_panel_set_gap(panel_handle, 0, 32), cleanup, TAG,
                          "Set gap failed");

#if 0
        bool swap_xy = false;
        bool mirror_x = false;
        bool mirror_y = false;
        lcd_get_orientation_flags(HW_LCD_BASE_SWAP_XY,
                                  HW_LCD_BASE_MIRROR_X,
                                  HW_LCD_BASE_MIRROR_Y,
                                  rotation,
                                  &swap_xy,
                                  &mirror_x,
                                  &mirror_y);
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_swap_xy(panel_handle, swap_xy));
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_mirror(panel_handle, mirror_x, mirror_y));
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_invert_color(panel_handle, true));
#endif
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_disp_on_off(panel_handle, true));
        out_panels[i].panel_io = io_handle;
        out_panels[i].panel = panel_handle;
        created_panels = i + 1;

        lcd_fill_screen(out_panels[i].panel, 0x0000);
        vTaskDelay(pdMS_TO_TICKS(500));

        // 6. Turn on LCD backlight
        ESP_LOGD(TAG, "Turn on LCD backlight");
        ESP_GOTO_ON_ERROR(gpio_set_level(bl_pins[i], LCD_BL_ON_LEVEL), cleanup, TAG,
                          "Turn on backlight failed");

        ESP_LOGI(TAG, "Display %d initialized (CS GPIO %d)", (int)i, (int)cs_pins[i]);
    }

    if (out_count) {
        *out_count = created_panels;
    }
    return ESP_OK;

cleanup:
    for (size_t j = 0; j < created_panels; ++j) {
        if (out_panels[j].panel) {
            esp_lcd_panel_disp_on_off(out_panels[j].panel, false);
            esp_lcd_panel_del(out_panels[j].panel);
            out_panels[j].panel = NULL;
        }
        if (out_panels[j].panel_io) {
            esp_lcd_panel_io_del(out_panels[j].panel_io);
            out_panels[j].panel_io = NULL;
        }
    }

    if (bus_initialized_in_call) {
        spi_bus_free(SPI2_HOST);
        s_bus_initialized = false;
    }

    return ret;
}

static void lcd_fill_screen(esp_lcd_panel_handle_t panel_handle, uint16_t color) {
    uint32_t pixel_count = BSP_LCD_H_RES * BSP_LCD_V_RES;
    uint8_t* color_buf = heap_caps_malloc(pixel_count * 2, MALLOC_CAP_DMA);
    if (color_buf == NULL) {
        ESP_LOGE("LCD", "malloc failed");
        return;
    }

    uint8_t color_high = (color >> 8) & 0xFF;
    uint8_t color_low = color & 0xFF;

    for (uint32_t i = 0; i < pixel_count; i++) {
        color_buf[i * 2] = color_high;
        color_buf[i * 2 + 1] = color_low;
    }
    esp_lcd_panel_draw_bitmap(panel_handle, 0, 0, BSP_LCD_H_RES, BSP_LCD_V_RES,
                              (uint16_t*)color_buf);
    free(color_buf);
}

#if 0
void hw_mulit_main(void) {
    esp_lv_adapter_rotation_t rotation = ESP_LV_ADAPTER_ROTATE_0;
    esp_lv_adapter_tear_avoid_mode_t tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_DEFAULT;
    hw_multi_panel_t panels[HW_MULTI_DISPLAY_COUNT] = {0};
    size_t panel_count = 0;
    ESP_ERROR_CHECK(
        hw_multi_lcd_init(panels, HW_MULTI_DISPLAY_COUNT, tear_avoid_mode, rotation, &panel_count));

    while (1) {
        lcd_fill_screen(panels[0].panel, 0xF800);  // fill with red
        lcd_fill_screen(panels[1].panel, 0xF800);  // fill with red
        vTaskDelay(pdMS_TO_TICKS(2000));

        lcd_fill_screen(panels[0].panel, 0x07E0);  // fill with green
        lcd_fill_screen(panels[1].panel, 0x07E0);  // fill with green
        vTaskDelay(pdMS_TO_TICKS(2000));

        lcd_fill_screen(panels[0].panel, 0x001F);  // fill with blue
        lcd_fill_screen(panels[1].panel, 0x001F);  // fill with blue
        vTaskDelay(pdMS_TO_TICKS(2000));

        lcd_fill_screen(panels[0].panel, 0xFFE0);  // fill with yellow
        lcd_fill_screen(panels[1].panel, 0xFFE0);  // fill with blue
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
#endif
