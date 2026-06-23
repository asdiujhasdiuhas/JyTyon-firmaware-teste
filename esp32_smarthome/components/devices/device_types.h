#pragma once
// ============================================================
//  device_types.h — Structs for every device type
// ============================================================
#include <stdint.h>
#include <stdbool.h>

// ---- Generic device type enum ------------------------------
typedef enum {
    DEV_TYPE_RELAY   = 0,
    DEV_TYPE_LIGHT,
    DEV_TYPE_PLUG,
    DEV_TYPE_TV,
    DEV_TYPE_VACUUM,
    DEV_TYPE_SENSOR_ENERGY,
    DEV_TYPE_SENSOR_WATER,
    DEV_TYPE_COUNT,
} device_type_t;

// ---- Vacuum states -----------------------------------------
typedef enum {
    VACUUM_IDLE     = 0,
    VACUUM_CLEANING,
    VACUUM_DOCKED,
    VACUUM_RETURNING,
    VACUUM_PAUSED,
    VACUUM_ERROR,
} vacuum_state_t;

// ---- Per-type state structs --------------------------------

typedef struct {
    bool state;                     // ON/OFF
    uint8_t brightness;             // 0-100
    uint16_t color_temp;            // Kelvin (optional)
    uint8_t r, g, b;                // RGB (optional)
} light_state_t;

typedef struct {
    bool     state;                 // ON/OFF
    uint16_t power_w;               // current consumption (W)
    float    energy_kwh;            // total kWh (session)
} plug_state_t;

typedef struct {
    bool    state;                  // ON/OFF
    uint8_t volume;                 // 0-100
    uint8_t channel;
    char    input[16];              // "HDMI1", "Netflix", etc.
    bool    muted;
} tv_state_t;

typedef struct {
    vacuum_state_t state;
    uint8_t        battery_pct;     // 0-100
    uint8_t        clean_pct;       // 0-100 (area cleaned)
    uint32_t       clean_area_m2;   // area in m²
    uint32_t       clean_time_sec;  // duration
    bool           fan_boost;
} vacuum_state_t_data;

// ---- Master device record ----------------------------------
typedef struct {
    char          id[32];           // unique ID e.g. "luz_sala"
    char          name[48];         // friendly name e.g. "Luz da Sala"
    char          room[24];         // room e.g. "Sala"
    device_type_t type;
    bool          available;        // last seen online
    bool          favorite;         // show on home screen

    // MQTT topics (pre-built at registration)
    char topic_state[80];
    char topic_set[80];

    // Payload union
    union {
        light_state_t      light;
        plug_state_t       plug;
        tv_state_t         tv;
        vacuum_state_t_data vacuum;
        bool               relay;   // simple ON/OFF
    };

    // Icon (LVGL symbol or custom glyph ID)
    const char *icon;

    // UI handle (set by UI layer, opaque to device manager)
    void *ui_card;
} device_t;

// ---- Energy sensor -----------------------------------------
typedef struct {
    float power_w;
    float energy_kwh_today;
    float energy_kwh[7];            // last 7 days
    float pct_lights;
    float pct_plugs;
    float pct_tv;
    float pct_ac;
    float pct_other;
} energy_data_t;

// ---- Water sensor ------------------------------------------
typedef struct {
    float liters_today;
    float liters_week;
    float liters_history[7];        // last 7 days
} water_data_t;
