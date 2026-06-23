#pragma once
// ============================================================
//  event_types.h — All event IDs used in the event bus
// ============================================================
#include <stdint.h>
#include <stdbool.h>

// ---- Event IDs ---------------------------------------------
typedef enum {
    // MQTT → Device Manager → UI
    EVT_DEVICE_STATE_CHANGED = 0,   // any device state updated
    EVT_ENERGY_UPDATED,             // energy sensor data
    EVT_WATER_UPDATED,              // water sensor data
    EVT_RELAY_STATE_CHANGED,        // main relay changed

    // UI → MQTT
    EVT_UI_TOGGLE_DEVICE,           // user toggled a device
    EVT_UI_SET_BRIGHTNESS,          // user moved brightness slider
    EVT_UI_RELAY_TOGGLE,            // user pressed main relay
    EVT_UI_VACUUM_CMD,              // vacuum command (start/stop/dock)
    EVT_UI_TV_CMD,                  // TV command

    // System
    EVT_WIFI_CONNECTED,
    EVT_WIFI_DISCONNECTED,
    EVT_MQTT_CONNECTED,
    EVT_MQTT_DISCONNECTED,
    EVT_TIME_UPDATED,               // NTP sync done

    EVT_COUNT
} event_id_t;

// ---- Payloads ----------------------------------------------

typedef struct {
    char     device_id[32];         // unique device identifier
    bool     state;                 // ON / OFF
    uint8_t  brightness;            // 0-100 (lights)
    uint16_t power_w;               // watts (plugs)
    char     status_str[24];        // vacuum: "idle","cleaning","docked"
    int16_t  volume;                // TV volume 0-100
} evt_device_state_t;

typedef struct {
    float    power_w;               // current power
    float    energy_kwh_today;
    float    energy_kwh[7];         // last 7 days
    float    pct_lights;
    float    pct_plugs;
    float    pct_tv;
    float    pct_ac;
    float    pct_other;
} evt_energy_t;

typedef struct {
    float    liters_today;
    float    liters_week;
} evt_water_t;

typedef struct {
    char     device_id[32];
    bool     target_state;
} evt_ui_toggle_t;

typedef struct {
    char     device_id[32];
    uint8_t  brightness;
} evt_ui_brightness_t;

typedef enum {
    VACUUM_CMD_START = 0,
    VACUUM_CMD_STOP,
    VACUUM_CMD_DOCK,
    VACUUM_CMD_PAUSE,
} vacuum_cmd_t;

typedef struct {
    char         device_id[32];
    vacuum_cmd_t cmd;
} evt_ui_vacuum_t;
