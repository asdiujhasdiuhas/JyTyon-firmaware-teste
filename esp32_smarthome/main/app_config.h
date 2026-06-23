#pragma once

// ============================================================
//  app_config.h — Global configuration for Smart Home Panel
// ============================================================

// ----- Display -----------------------------------------------
#define DISPLAY_WIDTH           480
#define DISPLAY_HEIGHT          480
#define DISPLAY_BUF_LINES       40      // lines per DMA buffer
#define DISPLAY_BUF_SIZE        (DISPLAY_WIDTH * DISPLAY_BUF_LINES * 2)

// SPI / parallel pins — adjust to your board
#define LCD_HOST                SPI2_HOST
#define PIN_LCD_CS              10
#define PIN_LCD_DC              9
#define PIN_LCD_RST             8
#define PIN_LCD_BL              45      // backlight PWM
#define PIN_LCD_CLK             12
#define PIN_LCD_MOSI            11

// Touch (I2C GT911 / CST816)
#define PIN_TOUCH_SDA           4
#define PIN_TOUCH_SCL           5
#define PIN_TOUCH_RST           38
#define PIN_TOUCH_INT           3

// ----- Relay -------------------------------------------------
#define PIN_RELAY               GPIO_NUM_40
#define RELAY_ACTIVE_HIGH       1       // 1 = active HIGH, 0 = active LOW

// ----- WiFi --------------------------------------------------
#define WIFI_SSID               "SUA_REDE_WIFI"
#define WIFI_PASSWORD           "SUA_SENHA_WIFI"
#define WIFI_RECONNECT_DELAY_MS 5000

// ----- MQTT --------------------------------------------------
#define MQTT_BROKER_URI         "mqtt://192.168.1.100"  // Home Assistant IP
#define MQTT_PORT               1883
#define MQTT_USERNAME           "mqtt_user"
#define MQTT_PASSWORD           "mqtt_pass"
#define MQTT_CLIENT_ID          "esp32_smarthome_panel"
#define MQTT_KEEPALIVE_SEC      60
#define MQTT_QOS_DEFAULT        1

// ----- NTP ---------------------------------------------------
#define NTP_SERVER              "pool.ntp.org"
#define NTP_TIMEZONE            "BRT3"   // Brasília Time (UTC-3)

// ----- OTA ---------------------------------------------------
#define OTA_SERVER_URL          "http://192.168.1.100:8080/firmware.bin"

// ----- LVGL --------------------------------------------------
#define LVGL_TICK_PERIOD_MS     2
#define LVGL_TASK_STACK_SIZE    (24 * 1024)
#define LVGL_TASK_PRIORITY      5
#define LVGL_TASK_CORE          0

// ----- Device limits -----------------------------------------
#define MAX_LIGHTS              16
#define MAX_PLUGS               16
#define MAX_TVS                 8
#define MAX_VACUUMS             4
#define MAX_DEVICES_TOTAL       (MAX_LIGHTS + MAX_PLUGS + MAX_TVS + MAX_VACUUMS + 1)

// ----- Energy history ----------------------------------------
#define ENERGY_HISTORY_DAYS     7
#define ENERGY_HISTORY_HOURS    24
