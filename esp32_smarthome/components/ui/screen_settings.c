// ============================================================
//  screen_settings.c — WiFi, MQTT, Brilho, Reinício, OTA
// ============================================================
#include "screen_settings.h"
#include "ui_theme.h"
#include "mqtt_manager.h"
#include "event_bus.h"
#include "app_config.h"
#include "lvgl.h"
#include "esp_wifi.h"
#include "esp_ota_ops.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_restart.h"
#include "driver/ledc.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *s_screen       = NULL;
static lv_obj_t *s_wifi_lbl     = NULL;
static lv_obj_t *s_mqtt_lbl     = NULL;
static lv_obj_t *s_ota_bar      = NULL;
static lv_obj_t *s_ota_lbl      = NULL;

// ---- Backlight PWM -----------------------------------------
static void set_backlight(uint8_t pct)
{
    uint32_t duty = (pct * 8191) / 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

static void brightness_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    uint8_t val = (uint8_t)lv_slider_get_value(slider);
    set_backlight(val);
}

// ---- Restart -----------------------------------------------
static void restart_cb(lv_event_t *e)
{
    // Show confirmation msgbox
    static const char *btns[] = {"Sim", "Cancelar", ""};
    lv_obj_t *mbox = lv_msgbox_create(NULL, "Reiniciar?",
        "O painel será reiniciado agora.", btns, false);
    lv_obj_center(mbox);
    lv_obj_set_style_bg_color(mbox, C_BG_ELEVATED, 0);
    lv_obj_set_style_text_color(mbox, C_TEXT_PRIMARY, 0);
    lv_obj_add_event_cb(mbox, [](lv_event_t *ev) {
        lv_obj_t *obj = lv_event_get_current_target(ev);
        uint16_t btn_id = lv_msgbox_get_active_btn(obj);
        if (btn_id == 0) esp_restart();
        else lv_msgbox_close(obj);
    }, LV_EVENT_VALUE_CHANGED, NULL);
}

// ---- OTA ---------------------------------------------------
static void ota_task(void *arg)
{
    esp_http_client_config_t http_cfg = {
        .url = OTA_SERVER_URL,
        .timeout_ms = 10000,
    };
    esp_https_ota_config_t ota_cfg = { .http_config = &http_cfg };
    esp_https_ota_handle_t handle = NULL;

    esp_err_t err = esp_https_ota_begin(&ota_cfg, &handle);
    if (err != ESP_OK) {
        lv_async_call([](void *a) {
            if (s_ota_lbl) lv_label_set_text(s_ota_lbl, "OTA: Falha ao conectar");
        }, NULL);
        vTaskDelete(NULL);
        return;
    }

    esp_app_desc_t app_desc;
    esp_https_ota_get_img_desc(handle, &app_desc);

    while (1) {
        err = esp_https_ota_perform(handle);
        if (err != ESP_ERR_HTTPS_OTA_IN_PROGRESS) break;

        int total   = esp_https_ota_get_image_size(handle);
        int written = esp_https_ota_get_image_len_read(handle);
        int pct     = (total > 0) ? (written * 100 / total) : 0;

        static int last_pct = -1;
        if (pct != last_pct) {
            last_pct = pct;
            lv_async_call([](void *a) {
                int p = (int)(intptr_t)a;
                if (s_ota_bar) lv_bar_set_value(s_ota_bar, p, LV_ANIM_ON);
                if (s_ota_lbl) {
                    char buf[32];
                    snprintf(buf, sizeof(buf), "Baixando... %d%%", p);
                    lv_label_set_text(s_ota_lbl, buf);
                }
            }, (void *)(intptr_t)pct);
        }
    }

    if (esp_https_ota_finish(handle) == ESP_OK) {
        lv_async_call([](void *a) {
            if (s_ota_lbl)
                lv_label_set_text(s_ota_lbl, "OTA concluído! Reiniciando...");
        }, NULL);
        vTaskDelay(pdMS_TO_TICKS(2000));
        esp_restart();
    } else {
        lv_async_call([](void *a) {
            if (s_ota_lbl)
                lv_label_set_text(s_ota_lbl, "OTA: Erro na atualização");
        }, NULL);
    }
    vTaskDelete(NULL);
}

static void ota_btn_cb(lv_event_t *e)
{
    if (s_ota_lbl) lv_label_set_text(s_ota_lbl, "Iniciando OTA...");
    if (s_ota_bar) lv_bar_set_value(s_ota_bar, 0, LV_ANIM_OFF);
    xTaskCreate(ota_task, "ota_task", 8192, NULL, 5, NULL);
}

// ---- Row builder helper ------------------------------------
static lv_obj_t *build_row(lv_obj_t *parent,
                             const char *icon,
                             const char *label,
                             lv_color_t color)
{
    lv_obj_t *row = ui_create_card(parent, LV_PCT(100), 56);
    lv_obj_set_style_bg_color(row, C_BG_ELEVATED, 0);

    lv_obj_t *ico = lv_label_create(row);
    lv_label_set_text(ico, icon);
    lv_obj_set_style_text_color(ico, color, 0);
    lv_obj_set_style_text_font(ico, FONT_LABEL, 0);
    lv_obj_align(ico, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *lbl = lv_label_create(row);
    lv_label_set_text(lbl, label);
    lv_obj_set_style_text_color(lbl, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(lbl, FONT_BODY, 0);
    lv_obj_align_to(lbl, ico, LV_ALIGN_OUT_RIGHT_MID, 10, 0);

    return row;
}

// ---- Public ------------------------------------------------
lv_obj_t *screen_settings_create(void)
{
    s_screen = lv_obj_create(NULL);
    lv_obj_add_style(s_screen, &g_style_screen, 0);
    lv_obj_set_scroll_dir(s_screen, LV_DIR_VER);
    lv_obj_set_style_pad_row(s_screen, CARD_GAP, 0);
    lv_obj_set_flex_flow(s_screen, LV_FLEX_FLOW_COLUMN);

    // Title
    lv_obj_t *title = lv_label_create(s_screen);
    lv_label_set_text(title, "Configurações");
    lv_obj_set_style_text_color(title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(title, FONT_TITLE, 0);

    // ---- WiFi card ----
    lv_obj_t *wifi_card = ui_create_card(s_screen, LV_PCT(100), 72);
    lv_obj_set_style_bg_color(wifi_card, C_BG_ELEVATED, 0);

    lv_obj_t *wifi_icon = lv_label_create(wifi_card);
    lv_label_set_text(wifi_icon, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_color(wifi_icon, C_ACCENT_BLUE, 0);
    lv_obj_set_style_text_font(wifi_icon, FONT_HEADING, 0);
    lv_obj_align(wifi_icon, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *wifi_title = lv_label_create(wifi_card);
    lv_label_set_text(wifi_title, "WiFi");
    lv_obj_set_style_text_color(wifi_title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(wifi_title, FONT_LABEL, 0);
    lv_obj_align_to(wifi_title, wifi_icon, LV_ALIGN_OUT_RIGHT_MID, 10, -10);

    s_wifi_lbl = lv_label_create(wifi_card);
    // Get real SSID
    wifi_ap_record_t ap_info;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%s  •  RSSI: %d dBm",
                 ap_info.ssid, ap_info.rssi);
        lv_label_set_text(s_wifi_lbl, buf);
    } else {
        lv_label_set_text(s_wifi_lbl, "Desconectado");
    }
    lv_obj_set_style_text_color(s_wifi_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(s_wifi_lbl, FONT_SMALL, 0);
    lv_obj_align_to(s_wifi_lbl, wifi_title, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 4);

    lv_obj_t *wifi_dot = ui_create_status_dot(wifi_card, true);
    lv_obj_align(wifi_dot, LV_ALIGN_RIGHT_MID, 0, 0);

    // ---- MQTT card ----
    lv_obj_t *mqtt_card = ui_create_card(s_screen, LV_PCT(100), 72);
    lv_obj_set_style_bg_color(mqtt_card, C_BG_ELEVATED, 0);

    lv_obj_t *mqtt_icon = lv_label_create(mqtt_card);
    lv_label_set_text(mqtt_icon, LV_SYMBOL_CALL);
    lv_obj_set_style_text_color(mqtt_icon, C_ACCENT_GREEN, 0);
    lv_obj_set_style_text_font(mqtt_icon, FONT_HEADING, 0);
    lv_obj_align(mqtt_icon, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *mqtt_title = lv_label_create(mqtt_card);
    lv_label_set_text(mqtt_title, "MQTT Broker");
    lv_obj_set_style_text_color(mqtt_title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(mqtt_title, FONT_LABEL, 0);
    lv_obj_align_to(mqtt_title, mqtt_icon, LV_ALIGN_OUT_RIGHT_MID, 10, -10);

    s_mqtt_lbl = lv_label_create(mqtt_card);
    char mqtt_buf[64];
    snprintf(mqtt_buf, sizeof(mqtt_buf), "%s:%d  •  %s",
             MQTT_BROKER_URI, MQTT_PORT,
             mqtt_manager_is_connected() ? "Conectado" : "Desconectado");
    lv_label_set_text(s_mqtt_lbl, mqtt_buf);
    lv_obj_set_style_text_color(s_mqtt_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(s_mqtt_lbl, FONT_SMALL, 0);
    lv_obj_align_to(s_mqtt_lbl, mqtt_title, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 4);

    lv_obj_t *mqtt_dot = ui_create_status_dot(mqtt_card,
                             mqtt_manager_is_connected());
    lv_obj_align(mqtt_dot, LV_ALIGN_RIGHT_MID, 0, 0);

    // ---- Brightness card ----
    lv_obj_t *bri_card = ui_create_card(s_screen, LV_PCT(100), 72);
    lv_obj_set_style_bg_color(bri_card, C_BG_ELEVATED, 0);

    lv_obj_t *bri_icon = lv_label_create(bri_card);
    lv_label_set_text(bri_icon, LV_SYMBOL_IMAGE);
    lv_obj_set_style_text_color(bri_icon, C_ACCENT_AMBER, 0);
    lv_obj_set_style_text_font(bri_icon, FONT_HEADING, 0);
    lv_obj_align(bri_icon, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *bri_title = lv_label_create(bri_card);
    lv_label_set_text(bri_title, "Brilho da Tela");
    lv_obj_set_style_text_color(bri_title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(bri_title, FONT_LABEL, 0);
    lv_obj_align_to(bri_title, bri_icon, LV_ALIGN_OUT_RIGHT_MID, 10, 0);

    lv_obj_t *bri_slider = lv_slider_create(bri_card);
    lv_obj_set_size(bri_slider, LV_PCT(100), 8);
    lv_obj_align(bri_slider, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_slider_set_range(bri_slider, 10, 100);
    lv_slider_set_value(bri_slider, 80, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bri_slider, C_BG_OVERLAY, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bri_slider, C_ACCENT_AMBER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(bri_slider, C_ACCENT_AMBER, LV_PART_KNOB);
    lv_obj_set_style_radius(bri_slider, RADIUS_PILL, 0);
    lv_obj_set_style_pad_all(bri_slider, 6, LV_PART_KNOB);
    lv_obj_add_event_cb(bri_slider, brightness_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // ---- Firmware info ----
    lv_obj_t *fw_card = ui_create_card(s_screen, LV_PCT(100), 56);
    lv_obj_set_style_bg_color(fw_card, C_BG_ELEVATED, 0);

    const esp_app_desc_t *app = esp_app_get_description();
    lv_obj_t *fw_icon = lv_label_create(fw_card);
    lv_label_set_text(fw_icon, LV_SYMBOL_EDIT);
    lv_obj_set_style_text_color(fw_icon, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(fw_icon, FONT_LABEL, 0);
    lv_obj_align(fw_icon, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *fw_lbl = lv_label_create(fw_card);
    char fw_buf[64];
    snprintf(fw_buf, sizeof(fw_buf), "Firmware: %s  (%s)",
             app->version, app->date);
    lv_label_set_text(fw_lbl, fw_buf);
    lv_obj_set_style_text_color(fw_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(fw_lbl, FONT_SMALL, 0);
    lv_obj_align_to(fw_lbl, fw_icon, LV_ALIGN_OUT_RIGHT_MID, 10, 0);

    // ---- OTA card ----
    lv_obj_t *ota_card = ui_create_card(s_screen, LV_PCT(100), 96);
    lv_obj_set_style_bg_color(ota_card, C_BG_ELEVATED, 0);

    lv_obj_t *ota_icon = lv_label_create(ota_card);
    lv_label_set_text(ota_icon, LV_SYMBOL_DOWNLOAD);
    lv_obj_set_style_text_color(ota_icon, C_ACCENT_BLUE, 0);
    lv_obj_set_style_text_font(ota_icon, FONT_HEADING, 0);
    lv_obj_align(ota_icon, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *ota_title = lv_label_create(ota_card);
    lv_label_set_text(ota_title, "Atualização OTA");
    lv_obj_set_style_text_color(ota_title, C_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(ota_title, FONT_LABEL, 0);
    lv_obj_align_to(ota_title, ota_icon, LV_ALIGN_OUT_RIGHT_MID, 10, 0);

    s_ota_bar = lv_bar_create(ota_card);
    lv_obj_set_size(s_ota_bar, LV_PCT(100), 8);
    lv_obj_align(s_ota_bar, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_bar_set_range(s_ota_bar, 0, 100);
    lv_bar_set_value(s_ota_bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_ota_bar, C_BG_OVERLAY, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_ota_bar, C_ACCENT_BLUE, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_ota_bar, RADIUS_PILL, 0);

    s_ota_lbl = lv_label_create(ota_card);
    lv_label_set_text(s_ota_lbl, "Pronto para atualizar");
    lv_obj_set_style_text_color(s_ota_lbl, C_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(s_ota_lbl, FONT_SMALL, 0);
    lv_obj_align(s_ota_lbl, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    lv_obj_t *ota_btn = lv_btn_create(ota_card);
    lv_obj_set_size(ota_btn, 100, 32);
    lv_obj_align(ota_btn, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(ota_btn, C_ACCENT_BLUE, 0);
    lv_obj_set_style_bg_opa(ota_btn, LV_OPA_20, 0);
    lv_obj_set_style_border_color(ota_btn, C_ACCENT_BLUE, 0);
    lv_obj_set_style_border_width(ota_btn, 1, 0);
    lv_obj_set_style_radius(ota_btn, RADIUS_BTN, 0);
    lv_obj_add_event_cb(ota_btn, ota_btn_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *ota_btn_lbl = lv_label_create(ota_btn);
    lv_label_set_text(ota_btn_lbl, LV_SYMBOL_DOWNLOAD " Atualizar");
    lv_obj_set_style_text_color(ota_btn_lbl, C_ACCENT_BLUE, 0);
    lv_obj_set_style_text_font(ota_btn_lbl, FONT_SMALL, 0);
    lv_obj_center(ota_btn_lbl);

    // ---- Restart button ----
    lv_obj_t *rst_btn = lv_btn_create(s_screen);
    lv_obj_set_size(rst_btn, LV_PCT(100), 48);
    lv_obj_set_style_bg_color(rst_btn, C_ACCENT_RED, 0);
    lv_obj_set_style_bg_opa(rst_btn, LV_OPA_20, 0);
    lv_obj_set_style_border_color(rst_btn, C_ACCENT_RED, 0);
    lv_obj_set_style_border_width(rst_btn, 1, 0);
    lv_obj_set_style_radius(rst_btn, RADIUS_BTN, 0);
    lv_obj_add_event_cb(rst_btn, restart_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *rst_lbl = lv_label_create(rst_btn);
    lv_label_set_text(rst_lbl, LV_SYMBOL_REFRESH "  Reiniciar Dispositivo");
    lv_obj_set_style_text_color(rst_lbl, C_ACCENT_RED, 0);
    lv_obj_set_style_text_font(rst_lbl, FONT_LABEL, 0);
    lv_obj_center(rst_lbl);

    return s_screen;
}

void screen_settings_destroy(void)
{
    s_screen = s_wifi_lbl = s_mqtt_lbl = NULL;
    s_ota_bar = s_ota_lbl = NULL;
}
