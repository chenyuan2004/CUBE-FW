

## components
```bash
idf.py add-dependency "waveshare/esp_lcd_st7735^1.0.1"
idf.py add-dependency "espressif/esp_lv_eaf_player^0.2.0"
idf.py add-dependency "espressif/servo^0.1.0"
# idf.py add-dependency "espressif/esp_lv_fs^1.0.1"
# idf.py add-dependency "espressif/esp_lvgl_adapter^0.4.1"
```

## partition
partitions/cube/16m.csv

## build
### 下載ASSETS
```bash
export FLASH_ASSETS=1 
```
## kconfig
- CONFIG_BOARD_TYPE_HIGHCOM_CUBE_WIFI_V1_BOARD=y
- CONFIG_USE_HOTSPOT_WIFI_PROVISIONING=n
- CONFIG_USE_ACOUSTIC_WIFI_PROVISIONING=y
- CONFIG_USE_ESP_BLUFI_WIFI_PROVISIONING=y
- CONFIG_OTA_URL="http://192.168.255.37:8002/xiaozhi/ota/"


## config
http://192.168.255.37:8002/xiaozhi/ota/
http://172.16.255.81:8989/xiaozhi/ota/
http://172.16.255.181:8002/xiaozhi/ota/

https://api.tenclass.net/xiaozhi/ota/

ws://192.168.255.37:8000/xiaozhi/v1/

mac d0:cf:13:25:58:08


## 待机显示
- 待机
- 充电中
- 低电量
- 断网


## issues
```bash
***ERROR*** A stack overflow in task mqtt_task has been detected.


Backtrace: 0x4038de9d:0x3fccb570 0x4038de65:0x3fccb590 0x4038edce:0x3fccb5b0 0x4039034a:0x3fccb630 0x4038eed4:0x3fccb650 0x4038eeca:0x00060423 |<-CORRUPTED
--- 0x4038de9d: panic_abort at /home/logan/workspace/esp/esp-idf/components/esp_system/panic.c:477
--- 0x4038de65: esp_system_abort at /home/logan/workspace/esp/esp-idf/components/esp_system/port/esp_system_chip.c:87
--- 0x4038edce: vApplicationStackOverflowHook at /home/logan/workspace/esp/esp-idf/components/freertos/FreeRTOS-Kernel/portable/xtensa/port.c:563
--- 0x4039034a: vTaskSwitchContext at /home/logan/workspace/esp/esp-idf/components/freertos/FreeRTOS-Kernel/tasks.c:3698
--- 0x4038eed4: _frxt_dispatch at /home/logan/workspace/esp/esp-idf/components/freertos/FreeRTOS-Kernel/portable/xtensa/portasm.S:451
--- 0x4038eeca: _frxt_int_exit at /home/logan/workspace/esp/esp-idf/components/freertos/FreeRTOS-Kernel/portable/xtensa/portasm.S:246

```

### qrcodegen.c冲突
使能CONFIG_LV_USE_QRCODE=y后，与esp_emote_gfx的同名qrcodegen.c链接冲突，通过修改文件名解决

./managed_components/espressif2022__esp_emote_gfx/src/widget/gfx_qrcode.c.bak
./managed_components/espressif2022__esp_emote_gfx/src/lib/qrcode/qrcodegen.c.bak


### 背光PWM和舵机PWM定时器冲突

背光和舵机的定时器分频不同，导致初始化失败

修改 iot_servo.c
```c
#define SERVO_LEDC_INIT_BITS LEDC_TIMER_13_BIT
```