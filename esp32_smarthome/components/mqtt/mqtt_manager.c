// ============================================================
//  mqtt_manager.c
// ============================================================
#include "mqtt_manager.h"
#include "mqtt_topics.h"
#include "device_manager.h"
#include "event_bus.h"
#include "app_config.h"
#include "mqtt_client.h"
#include "esp_log.h"
#include "cJSON.h"
#include <string.h>

static const char *TAG = "MQTT_MGR";

static esp_mqtt_client_handle_t s_client = NULL;
static bool s_connected = false;

// ---- Subscribe on connect ----------------------------------
static void subscribe_all(void)
{
    esp_mqtt_client_subscribe(s_client, TOPIC_ALL_LIGHTS,   MQTT_QOS_DEFAULT);
    esp_mqtt_client_subscribe(s_client, TOPIC_ALL_PLUGS,    MQTT_QOS_DEFAULT);
    esp_mqtt_client_subscribe(s_client, TOPIC_ALL_TVS,      MQTT_QOS_DEFAULT);
    esp_mqtt_client_subscribe(s_client, TOPIC_ALL_VACUUMS,  MQTT_QOS_DEFAULT);
    esp_mqtt_client_subscribe(s_client, TOPIC_RELAY_STATE,  MQTT_QOS_DEFAULT);
    esp_mqtt_client_subscribe(s_client, TOPIC_ENERGY_STATE, MQTT_QOS_DEFAULT);
    esp_mqtt_client_subscribe(s_client, TOPIC_WATER_STATE,  MQTT_QOS_DEFAULT);
    ESP_LOGI(TAG, "Subscribed to all topics");
}

// ---- Route incoming message --------------------------------
static void handle_message(const char *topic, size_t topic_len,
                            const char *data,  size_t data_len)
{
    char t[128] = {0};
    char d[256] = {0};
    if (topic_len >= sizeof(t)) topic_len = sizeof(t) - 1;
    if (data_len  >= sizeof(d)) data_len  = sizeof(d) - 1;
    memcpy(t, topic, topic_len);
    memcpy(d, data,  data_len);

    ESP_LOGD(TAG, "MSG [%s] = %s", t, d);

    // ---- Relay ----
    if (strcmp(t, TOPIC_RELAY_STATE) == 0) {
        bool on = (strcmp(d, "ON") == 0 || strcmp(d, "on") == 0 ||
                   strcmp(d, "1")  == 0);
        device_manager_set_relay_state(on);
        return;
    }

    // ---- Energy ----
    if (strcmp(t, TOPIC_ENERGY_STATE) == 0) {
        cJSON *root = cJSON_Parse(d);
        if (root) {
            energy_data_t e = {0};
            cJSON *pw  = cJSON_GetObjectItem(root, "power");
            cJSON *kwh = cJSON_GetObjectItem(root, "energy_today");
            cJSON *pl  = cJSON_GetObjectItem(root, "pct_lights");
            cJSON *pp  = cJSON_GetObjectItem(root, "pct_plugs");
            cJSON *pt  = cJSON_GetObjectItem(root, "pct_tv");
            cJSON *pa  = cJSON_GetObjectItem(root, "pct_ac");
            cJSON *po  = cJSON_GetObjectItem(root, "pct_other");
            cJSON *hist= cJSON_GetObjectItem(root, "history");
            if (pw)  e.power_w          = (float)pw->valuedouble;
            if (kwh) e.energy_kwh_today = (float)kwh->valuedouble;
            if (pl)  e.pct_lights = (float)pl->valuedouble;
            if (pp)  e.pct_plugs  = (float)pp->valuedouble;
            if (pt)  e.pct_tv     = (float)pt->valuedouble;
            if (pa)  e.pct_ac     = (float)pa->valuedouble;
            if (po)  e.pct_other  = (float)po->valuedouble;
            if (hist && cJSON_IsArray(hist)) {
                int idx = 0;
                cJSON *day;
                cJSON_ArrayForEach(day, hist) {
                    if (idx >= 7) break;
                    e.energy_kwh[idx++] = (float)day->valuedouble;
                }
            }
            device_manager_update_energy(&e);
            cJSON_Delete(root);
        }
        return;
    }

    // ---- Water ----
    if (strcmp(t, TOPIC_WATER_STATE) == 0) {
        cJSON *root = cJSON_Parse(d);
        if (root) {
            water_data_t w = {0};
            cJSON *lt = cJSON_GetObjectItem(root, "today");
            cJSON *lw = cJSON_GetObjectItem(root, "week");
            if (lt) w.liters_today = (float)lt->valuedouble;
            if (lw) w.liters_week  = (float)lw->valuedouble;
            device_manager_update_water(&w);
            cJSON_Delete(root);
        }
        return;
    }

    // ---- Generic device (light/plug/tv/vacuum) ----
    // Extract device name from topic: home/<type>/<name>/state
    char dev_name[32] = {0};
    mqtt_topic_extract_name(t, dev_name, sizeof(dev_name));
    if (dev_name[0]) {
        device_manager_update_from_json(dev_name, d);
    }
}

// ---- MQTT event handler ------------------------------------
static void mqtt_event_handler(void *handler_args,
                                esp_event_base_t base,
                                int32_t event_id,
                                void *event_data)
{
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;

    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "Connected to broker");
            s_connected = true;
            subscribe_all();
            event_bus_post(EVT_MQTT_CONNECTED, NULL, 0);
            break;

        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGW(TAG, "Disconnected from broker");
            s_connected = false;
            event_bus_post(EVT_MQTT_DISCONNECTED, NULL, 0);
            break;

        case MQTT_EVENT_DATA:
            handle_message(event->topic, event->topic_len,
                           event->data,  event->data_len);
            break;

        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "MQTT error");
            break;

        default: break;
    }
}

// ---- Init / Start ------------------------------------------
esp_err_t mqtt_manager_init(void)
{
    esp_mqtt_client_config_t cfg = {
        .broker.address.uri       = MQTT_BROKER_URI,
        .broker.address.port      = MQTT_PORT,
        .credentials.username     = MQTT_USERNAME,
        .credentials.authentication.password = MQTT_PASSWORD,
        .credentials.client_id    = MQTT_CLIENT_ID,
        .session.keepalive         = MQTT_KEEPALIVE_SEC,
        .session.last_will = {
            .topic   = MQTT_ROOT "/panel/status",
            .msg     = "offline",
            .qos     = 1,
            .retain  = true,
        },
    };

    s_client = esp_mqtt_client_init(&cfg);
    if (!s_client) return ESP_FAIL;

    esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID,
                                   mqtt_event_handler, NULL);
    return ESP_OK;
}

esp_err_t mqtt_manager_start(void)
{
    return esp_mqtt_client_start(s_client);
}

// ---- Publish helpers ---------------------------------------
esp_err_t mqtt_publish(const char *topic, const char *payload,
                        int qos, bool retain)
{
    if (!s_connected || !s_client) return ESP_ERR_INVALID_STATE;
    int msg_id = esp_mqtt_client_publish(s_client, topic, payload,
                                          0, qos, retain ? 1 : 0);
    return (msg_id >= 0) ? ESP_OK : ESP_FAIL;
}

esp_err_t mqtt_publish_relay(bool on)
{
    return mqtt_publish(TOPIC_RELAY_SET, on ? "ON" : "OFF",
                        MQTT_QOS_DEFAULT, false);
}

esp_err_t mqtt_publish_light(const char *name, bool on, uint8_t brightness)
{
    char topic[80];
    TOPIC_LIGHT_SET(name, topic);

    char payload[64];
    snprintf(payload, sizeof(payload),
             "{\"state\":\"%s\",\"brightness\":%d}",
             on ? "ON" : "OFF", brightness);
    return mqtt_publish(topic, payload, MQTT_QOS_DEFAULT, false);
}

esp_err_t mqtt_publish_plug(const char *name, bool on)
{
    char topic[80];
    TOPIC_PLUG_SET(name, topic);
    return mqtt_publish(topic, on ? "ON" : "OFF", MQTT_QOS_DEFAULT, false);
}

esp_err_t mqtt_publish_tv(const char *name, bool on, uint8_t volume)
{
    char topic[80];
    TOPIC_TV_SET(name, topic);
    char payload[64];
    snprintf(payload, sizeof(payload),
             "{\"state\":\"%s\",\"volume\":%d}",
             on ? "ON" : "OFF", volume);
    return mqtt_publish(topic, payload, MQTT_QOS_DEFAULT, false);
}

esp_err_t mqtt_publish_vacuum_cmd(const char *name, const char *cmd)
{
    char topic[80];
    TOPIC_VACUUM_SET(name, topic);
    char payload[64];
    snprintf(payload, sizeof(payload), "{\"command\":\"%s\"}", cmd);
    return mqtt_publish(topic, payload, MQTT_QOS_DEFAULT, false);
}

bool mqtt_manager_is_connected(void) { return s_connected; }
