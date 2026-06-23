// ============================================================
//  device_manager.c
// ============================================================
#include "device_manager.h"
#include "event_bus.h"
#include "event_types.h"
#include "app_config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "cJSON.h"
#include <string.h>
#include <stdlib.h>

static const char *TAG = "DEV_MGR";

static device_t      s_devices[MAX_DEVICES_TOTAL];
static uint8_t       s_count = 0;
static bool          s_relay_state = false;
static energy_data_t s_energy = {0};
static water_data_t  s_water  = {0};
static SemaphoreHandle_t s_mutex;

// ---- Init --------------------------------------------------
esp_err_t device_manager_init(void)
{
    s_mutex = xSemaphoreCreateMutex();
    return s_mutex ? ESP_OK : ESP_ERR_NO_MEM;
}

// ---- Register ----------------------------------------------
device_t *device_manager_register(const device_t *dev)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    if (s_count >= MAX_DEVICES_TOTAL) {
        xSemaphoreGive(s_mutex);
        ESP_LOGE(TAG, "Device table full");
        return NULL;
    }
    memcpy(&s_devices[s_count], dev, sizeof(device_t));
    device_t *stored = &s_devices[s_count++];
    xSemaphoreGive(s_mutex);
    ESP_LOGI(TAG, "Registered device [%s] '%s'", stored->id, stored->name);
    return stored;
}

// ---- Queries -----------------------------------------------
device_t *device_manager_find(const char *id)
{
    for (uint8_t i = 0; i < s_count; i++) {
        if (strcmp(s_devices[i].id, id) == 0) return &s_devices[i];
    }
    return NULL;
}

device_t *device_manager_get_by_index(uint8_t index)
{
    if (index >= s_count) return NULL;
    return &s_devices[index];
}

uint8_t device_manager_count(void) { return s_count; }

uint8_t device_manager_count_by_type(device_type_t type)
{
    uint8_t n = 0;
    for (uint8_t i = 0; i < s_count; i++)
        if (s_devices[i].type == type) n++;
    return n;
}

device_t *device_manager_iter_type(device_type_t type, uint8_t *i)
{
    while (*i < s_count) {
        device_t *d = &s_devices[(*i)++];
        if (d->type == type) return d;
    }
    return NULL;
}

// ---- JSON parser helper ------------------------------------
static vacuum_state_t str_to_vacuum_state(const char *s)
{
    if (!s) return VACUUM_IDLE;
    if (strcmp(s, "cleaning")  == 0) return VACUUM_CLEANING;
    if (strcmp(s, "docked")    == 0) return VACUUM_DOCKED;
    if (strcmp(s, "returning") == 0) return VACUUM_RETURNING;
    if (strcmp(s, "paused")    == 0) return VACUUM_PAUSED;
    if (strcmp(s, "error")     == 0) return VACUUM_ERROR;
    return VACUUM_IDLE;
}

esp_err_t device_manager_update_from_json(const char *device_id,
                                           const char *json_payload)
{
    device_t *dev = device_manager_find(device_id);
    if (!dev) return ESP_ERR_NOT_FOUND;

    cJSON *root = cJSON_Parse(json_payload);
    if (!root) {
        // Might be a plain "ON" / "OFF" or numeric
        if (strcmp(json_payload, "ON")  == 0 ||
            strcmp(json_payload, "on")  == 0) {
            switch (dev->type) {
                case DEV_TYPE_RELAY:  dev->relay = true;  break;
                case DEV_TYPE_LIGHT:  dev->light.state = true;  break;
                case DEV_TYPE_PLUG:   dev->plug.state = true;   break;
                case DEV_TYPE_TV:     dev->tv.state = true;     break;
                default: break;
            }
        } else if (strcmp(json_payload, "OFF") == 0 ||
                   strcmp(json_payload, "off") == 0) {
            switch (dev->type) {
                case DEV_TYPE_RELAY:  dev->relay = false;  break;
                case DEV_TYPE_LIGHT:  dev->light.state = false;  break;
                case DEV_TYPE_PLUG:   dev->plug.state = false;   break;
                case DEV_TYPE_TV:     dev->tv.state = false;     break;
                default: break;
            }
        }
        goto notify;
    }

    xSemaphoreTake(s_mutex, portMAX_DELAY);

    switch (dev->type) {
        case DEV_TYPE_LIGHT: {
            cJSON *state = cJSON_GetObjectItem(root, "state");
            cJSON *bri   = cJSON_GetObjectItem(root, "brightness");
            if (state) dev->light.state = strcmp(state->valuestring, "ON") == 0;
            if (bri)   dev->light.brightness = (uint8_t)bri->valueint;
            break;
        }
        case DEV_TYPE_PLUG: {
            cJSON *state = cJSON_GetObjectItem(root, "state");
            cJSON *pwr   = cJSON_GetObjectItem(root, "power");
            if (state) dev->plug.state = strcmp(state->valuestring, "ON") == 0;
            if (pwr)   dev->plug.power_w = (uint16_t)pwr->valuedouble;
            break;
        }
        case DEV_TYPE_TV: {
            cJSON *state = cJSON_GetObjectItem(root, "state");
            cJSON *vol   = cJSON_GetObjectItem(root, "volume");
            if (state) dev->tv.state = strcmp(state->valuestring, "ON") == 0;
            if (vol)   dev->tv.volume = (uint8_t)vol->valueint;
            break;
        }
        case DEV_TYPE_VACUUM: {
            cJSON *st  = cJSON_GetObjectItem(root, "state");
            cJSON *bat = cJSON_GetObjectItem(root, "battery");
            cJSON *pct = cJSON_GetObjectItem(root, "clean_pct");
            if (st)  dev->vacuum.state = str_to_vacuum_state(st->valuestring);
            if (bat) dev->vacuum.battery_pct = (uint8_t)bat->valueint;
            if (pct) dev->vacuum.clean_pct   = (uint8_t)pct->valueint;
            break;
        }
        default: break;
    }

    xSemaphoreGive(s_mutex);
    cJSON_Delete(root);

notify: {
        evt_device_state_t evt = {0};
        strncpy(evt.device_id, device_id, sizeof(evt.device_id) - 1);
        // fill generic fields
        switch (dev->type) {
            case DEV_TYPE_LIGHT:
                evt.state = dev->light.state;
                evt.brightness = dev->light.brightness;
                break;
            case DEV_TYPE_PLUG:
                evt.state = dev->plug.state;
                evt.power_w = dev->plug.power_w;
                break;
            case DEV_TYPE_TV:
                evt.state = dev->tv.state;
                evt.volume = dev->tv.volume;
                break;
            case DEV_TYPE_VACUUM:
                evt.state = dev->vacuum.state == VACUUM_CLEANING;
                evt.brightness = dev->vacuum.clean_pct;
                break;
            case DEV_TYPE_RELAY:
                evt.state = dev->relay;
                break;
            default: break;
        }
        event_bus_post(EVT_DEVICE_STATE_CHANGED, &evt, sizeof(evt));
    }

    return ESP_OK;
}

// ---- Direct setters ----------------------------------------
esp_err_t device_manager_set_relay_state(bool on)
{
    s_relay_state = on;
    evt_device_state_t evt = {0};
    strncpy(evt.device_id, "relay_main", sizeof(evt.device_id) - 1);
    evt.state = on;
    event_bus_post(EVT_RELAY_STATE_CHANGED, &evt, sizeof(evt));
    return ESP_OK;
}

esp_err_t device_manager_set_light_state(const char *id, bool on, uint8_t bri)
{
    device_t *d = device_manager_find(id);
    if (!d || d->type != DEV_TYPE_LIGHT) return ESP_ERR_NOT_FOUND;
    d->light.state = on;
    d->light.brightness = bri;
    const char *payload = on ? "ON" : "OFF";
    return device_manager_update_from_json(id, payload);
}

esp_err_t device_manager_set_plug_state(const char *id, bool on, uint16_t power_w)
{
    device_t *d = device_manager_find(id);
    if (!d || d->type != DEV_TYPE_PLUG) return ESP_ERR_NOT_FOUND;
    d->plug.state = on;
    d->plug.power_w = power_w;
    return device_manager_update_from_json(id, on ? "ON" : "OFF");
}

esp_err_t device_manager_set_tv_state(const char *id, bool on, uint8_t vol)
{
    device_t *d = device_manager_find(id);
    if (!d || d->type != DEV_TYPE_TV) return ESP_ERR_NOT_FOUND;
    d->tv.state = on;
    d->tv.volume = vol;
    return device_manager_update_from_json(id, on ? "ON" : "OFF");
}

esp_err_t device_manager_set_vacuum_state(const char *id,
                                           const char *state_str,
                                           uint8_t battery)
{
    device_t *d = device_manager_find(id);
    if (!d || d->type != DEV_TYPE_VACUUM) return ESP_ERR_NOT_FOUND;
    char json[64];
    snprintf(json, sizeof(json),
             "{\"state\":\"%s\",\"battery\":%d}", state_str, battery);
    return device_manager_update_from_json(id, json);
}

void device_manager_update_energy(const energy_data_t *data)
{
    memcpy(&s_energy, data, sizeof(energy_data_t));
    evt_energy_t evt = {
        .power_w           = data->power_w,
        .energy_kwh_today  = data->energy_kwh_today,
        .pct_lights        = data->pct_lights,
        .pct_plugs         = data->pct_plugs,
        .pct_tv            = data->pct_tv,
        .pct_ac            = data->pct_ac,
        .pct_other         = data->pct_other,
    };
    memcpy(evt.energy_kwh, data->energy_kwh, sizeof(data->energy_kwh));
    event_bus_post(EVT_ENERGY_UPDATED, &evt, sizeof(evt));
}

void device_manager_update_water(const water_data_t *data)
{
    memcpy(&s_water, data, sizeof(water_data_t));
    evt_water_t evt = {
        .liters_today = data->liters_today,
        .liters_week  = data->liters_week,
    };
    event_bus_post(EVT_WATER_UPDATED, &evt, sizeof(evt));
}

const energy_data_t *device_manager_get_energy(void) { return &s_energy; }
const water_data_t  *device_manager_get_water(void)  { return &s_water;  }
bool                 device_manager_get_relay(void)   { return s_relay_state; }
