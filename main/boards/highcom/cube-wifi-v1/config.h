#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE 24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

// 如果使用 Duplex I2S 模式，请注释下面一行
#define AUDIO_I2S_METHOD_SIMPLEX

#ifdef AUDIO_I2S_METHOD_SIMPLEX

#define AUDIO_I2S_MIC_GPIO_WS GPIO_NUM_7
#define AUDIO_I2S_MIC_GPIO_SCK GPIO_NUM_5
#define AUDIO_I2S_MIC_GPIO_DIN GPIO_NUM_6
#define AUDIO_I2S_SPK_GPIO_DOUT GPIO_NUM_2
#define AUDIO_I2S_SPK_GPIO_BCLK GPIO_NUM_42
#define AUDIO_I2S_SPK_GPIO_LRCK GPIO_NUM_41

#else

#define AUDIO_I2S_GPIO_WS GPIO_NUM_7
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_5
#define AUDIO_I2S_GPIO_DIN GPIO_NUM_6
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_2

#endif

#define MAGIC_BUTTON_GPIO GPIO_NUM_12

#define I2C_MASTER_SCL_IO GPIO_NUM_9 /*!< GPIO number used for I2C master clock */
#define I2C_MASTER_SDA_IO GPIO_NUM_8 /*!< GPIO number used for I2C master data  */
#define I2C_MASTER_NUM I2C_NUM_0     /*!< I2C port number for master dev */
#define I2C_MASTER_FREQ_HZ 400000    /*!< I2C master clock frequency */

#define BSP_LCD_H_RES (128)
#define BSP_LCD_V_RES (128)

/* LCD Pin Definitions */
#define BSP_LCD_MOSI (GPIO_NUM_38)  // SPI data output pin (ST7735 simplex, MISO not required)
#define BSP_LCD_SCLK (GPIO_NUM_16)  // SPI clock pin

#define BSP_LCD_DC_0 (GPIO_NUM_14)  // Command/data distinction pin
#define BSP_LCD_CS_0 (GPIO_NUM_4)   // Chip select pin
#define BSP_LCD_BL_0 (GPIO_NUM_17)  // Backlight pin

#define BSP_LCD_DC_1 (GPIO_NUM_48)  // Command/data distinction pin
#define BSP_LCD_CS_1 (GPIO_NUM_40)  // Chip select pin
#define BSP_LCD_BL_1 (GPIO_NUM_47)  // Backlight pin

#define BSP_LCD_RST (-1)

#define HW_MULTI_DISPLAY_COUNT (2)

#define HW_LCD_BASE_SWAP_XY (false)
#define HW_LCD_BASE_MIRROR_X (true)
#define HW_LCD_BASE_MIRROR_Y (true)

// backlight
#define BSP_BACKLIGHT_LEDC_TIMER (LEDC_TIMER_0)
#define BSP_BACKLIGHT_LEDC_CHANNEL_0 (LEDC_CHANNEL_0)
#define BSP_BACKLIGHT_LEDC_CHANNEL_1 (LEDC_CHANNEL_1)
#define BSP_BACKLIGHT_LEDC_CHANNEL_0_PIN (GPIO_NUM_17)
#define BSP_BACKLIGHT_LEDC_CHANNEL_1_PIN (GPIO_NUM_47)

// servo
#define BSP_SERVO_LEDC_TIMER (LEDC_TIMER_1)
#define BSP_SERVO_LEDC_CHANNEL_0 (LEDC_CHANNEL_2)
#define BSP_SERVO_LEDC_CHANNEL_1 (LEDC_CHANNEL_3)
#define BSP_SERVO_LEDC_CHANNEL_0_PIN (GPIO_NUM_13)
#define BSP_SERVO_LEDC_CHANNEL_1_PIN (GPIO_NUM_21)

#define ENABLE_DEBUG_CHARGE_MODE 1
#endif  // _BOARD_CONFIG_H_
