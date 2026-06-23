#pragma once
// ============================================================
//  mqtt_topics.h — Centralised topic strings & builders
// ============================================================
#include <stdio.h>

// ---- Root prefix -------------------------------------------
#define MQTT_ROOT               "home"

// ---- Wildcard subscriptions --------------------------------
#define TOPIC_ALL_LIGHTS        MQTT_ROOT "/light/+/state"
#define TOPIC_ALL_PLUGS         MQTT_ROOT "/plug/+/state"
#define TOPIC_ALL_TVS           MQTT_ROOT "/tv/+/state"
#define TOPIC_ALL_VACUUMS       MQTT_ROOT "/vacuum/+/state"
#define TOPIC_RELAY_STATE       MQTT_ROOT "/relay/main/state"
#define TOPIC_ENERGY_STATE      MQTT_ROOT "/sensor/energy/state"
#define TOPIC_WATER_STATE       MQTT_ROOT "/sensor/water/state"

// ---- Topic builder macros ----------------------------------
#define TOPIC_LIGHT_STATE(name, buf)  \
    snprintf(buf, sizeof(buf), MQTT_ROOT "/light/%s/state", name)
#define TOPIC_LIGHT_SET(name, buf)    \
    snprintf(buf, sizeof(buf), MQTT_ROOT "/light/%s/set", name)

#define TOPIC_PLUG_STATE(name, buf)   \
    snprintf(buf, sizeof(buf), MQTT_ROOT "/plug/%s/state", name)
#define TOPIC_PLUG_SET(name, buf)     \
    snprintf(buf, sizeof(buf), MQTT_ROOT "/plug/%s/set", name)

#define TOPIC_TV_STATE(name, buf)     \
    snprintf(buf, sizeof(buf), MQTT_ROOT "/tv/%s/state", name)
#define TOPIC_TV_SET(name, buf)       \
    snprintf(buf, sizeof(buf), MQTT_ROOT "/tv/%s/set", name)

#define TOPIC_VACUUM_STATE(name, buf) \
    snprintf(buf, sizeof(buf), MQTT_ROOT "/vacuum/%s/state", name)
#define TOPIC_VACUUM_SET(name, buf)   \
    snprintf(buf, sizeof(buf), MQTT_ROOT "/vacuum/%s/set", name)

#define TOPIC_RELAY_SET             MQTT_ROOT "/relay/main/set"

// ---- Extract device name from topic ------------------------
// e.g. "home/light/sala/state" → "sala"
static inline void mqtt_topic_extract_name(const char *topic,
                                            char *name_out,
                                            size_t name_len)
{
    // Format: home/<type>/<name>/state
    // Find the 3rd '/' and 4th '/'
    const char *p = topic;
    int slashes = 0;
    const char *start = NULL;
    while (*p) {
        if (*p == '/') {
            slashes++;
            if (slashes == 2) start = p + 1;
            if (slashes == 3) {
                size_t len = (size_t)(p - start);
                if (len >= name_len) len = name_len - 1;
                memcpy(name_out, start, len);
                name_out[len] = '\0';
                return;
            }
        }
        p++;
    }
    name_out[0] = '\0';
}
