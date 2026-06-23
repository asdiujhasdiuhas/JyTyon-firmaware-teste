#pragma once
// ============================================================
//  device_manager.h — Central device registry and state store
// ============================================================
#include "device_types.h"
#include "esp_err.h"
#include <stdbool.h>

// ---- Initialise / register ---------------------------------
esp_err_t device_manager_init(void);

// Register a new device (copies the struct).
// Returns pointer to the stored record (valid for app lifetime).
device_t *device_manager_register(const device_t *dev);

// ---- Queries -----------------------------------------------
device_t *device_manager_find(const char *id);
device_t *device_manager_get_by_index(uint8_t index);
uint8_t   device_manager_count(void);
uint8_t   device_manager_count_by_type(device_type_t type);

// Iterate devices of a specific type; returns NULL when done.
// Use i = 0 to start; increment until NULL.
device_t *device_manager_iter_type(device_type_t type, uint8_t *i);

// ---- State updates (called by MQTT layer) ------------------
// Update device state from JSON payload string.
// Posts EVT_DEVICE_STATE_CHANGED on the event bus.
esp_err_t device_manager_update_from_json(const char *device_id,
                                           const char *json_payload);

// Direct state setters
esp_err_t device_manager_set_light_state(const char *id,
                                          bool on,
                                          uint8_t brightness);
esp_err_t device_manager_set_plug_state(const char *id,
                                         bool on,
                                         uint16_t power_w);
esp_err_t device_manager_set_tv_state(const char *id,
                                       bool on,
                                       uint8_t volume);
esp_err_t device_manager_set_vacuum_state(const char *id,
                                           const char *state_str,
                                           uint8_t battery);
esp_err_t device_manager_set_relay_state(bool on);

// ---- Sensor data -------------------------------------------
void device_manager_update_energy(const energy_data_t *data);
void device_manager_update_water(const water_data_t *data);

const energy_data_t *device_manager_get_energy(void);
const water_data_t  *device_manager_get_water(void);
bool                 device_manager_get_relay(void);
