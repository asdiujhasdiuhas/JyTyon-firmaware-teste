#pragma once
// ============================================================
//  mqtt_manager.h — MQTT connection, pub/sub
// ============================================================
#include "esp_err.h"
#include <stdbool.h>

esp_err_t mqtt_manager_init(void);
esp_err_t mqtt_manager_start(void);

// Publish a retained or non-retained message
esp_err_t mqtt_publish(const char *topic,
                        const char *payload,
                        int qos,
                        bool retain);

// Convenience helpers
esp_err_t mqtt_publish_relay(bool on);
esp_err_t mqtt_publish_light(const char *name, bool on, uint8_t brightness);
esp_err_t mqtt_publish_plug(const char *name, bool on);
esp_err_t mqtt_publish_tv(const char *name, bool on, uint8_t volume);
esp_err_t mqtt_publish_vacuum_cmd(const char *name, const char *cmd);

bool mqtt_manager_is_connected(void);
