// ============================================================
//  event_bus.c — Thread-safe event bus via FreeRTOS queue
// ============================================================
#include "event_bus.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

static const char *TAG = "EVENT_BUS";

#define MAX_PAYLOAD_SIZE 256
#define EVENT_QUEUE_DEPTH 32

typedef struct {
    event_id_t  id;
    uint8_t     payload[MAX_PAYLOAD_SIZE];
    size_t      payload_size;
} event_msg_t;

typedef struct {
    event_handler_fn fn;
    void            *ctx;
} listener_t;

static listener_t   s_listeners[EVT_COUNT][EVENT_BUS_MAX_LISTENERS];
static uint8_t      s_listener_count[EVT_COUNT];
static SemaphoreHandle_t s_mutex;
static QueueHandle_t s_queue;
static TaskHandle_t  s_dispatch_task;

// ---- Dispatch task -----------------------------------------
static void dispatch_task(void *arg)
{
    event_msg_t msg;
    for (;;) {
        if (xQueueReceive(s_queue, &msg, portMAX_DELAY) == pdTRUE) {
            if (msg.id >= EVT_COUNT) continue;

            xSemaphoreTake(s_mutex, portMAX_DELAY);
            uint8_t count = s_listener_count[msg.id];
            listener_t listeners[EVENT_BUS_MAX_LISTENERS];
            memcpy(listeners, s_listeners[msg.id], count * sizeof(listener_t));
            xSemaphoreGive(s_mutex);

            for (uint8_t i = 0; i < count; i++) {
                if (listeners[i].fn) {
                    listeners[i].fn(msg.id,
                                    msg.payload_size ? msg.payload : NULL,
                                    listeners[i].ctx);
                }
            }
        }
    }
}

// ---- Public API --------------------------------------------
esp_err_t event_bus_init(void)
{
    memset(s_listeners, 0, sizeof(s_listeners));
    memset(s_listener_count, 0, sizeof(s_listener_count));

    s_mutex = xSemaphoreCreateMutex();
    if (!s_mutex) return ESP_ERR_NO_MEM;

    s_queue = xQueueCreate(EVENT_QUEUE_DEPTH, sizeof(event_msg_t));
    if (!s_queue) return ESP_ERR_NO_MEM;

    BaseType_t ret = xTaskCreatePinnedToCore(
        dispatch_task, "evt_bus", 4096, NULL, 4, &s_dispatch_task, 1);
    return (ret == pdPASS) ? ESP_OK : ESP_FAIL;
}

esp_err_t event_bus_subscribe(event_id_t id,
                               event_handler_fn handler,
                               void *ctx)
{
    if (id >= EVT_COUNT || !handler) return ESP_ERR_INVALID_ARG;

    xSemaphoreTake(s_mutex, portMAX_DELAY);
    if (s_listener_count[id] >= EVENT_BUS_MAX_LISTENERS) {
        xSemaphoreGive(s_mutex);
        ESP_LOGE(TAG, "Too many listeners for event %d", id);
        return ESP_ERR_NO_MEM;
    }
    listener_t *l = &s_listeners[id][s_listener_count[id]++];
    l->fn  = handler;
    l->ctx = ctx;
    xSemaphoreGive(s_mutex);
    return ESP_OK;
}

esp_err_t event_bus_post(event_id_t id,
                          const void *payload,
                          size_t payload_size)
{
    if (id >= EVT_COUNT) return ESP_ERR_INVALID_ARG;

    event_msg_t msg = {0};
    msg.id = id;
    if (payload && payload_size > 0) {
        size_t copy = payload_size > MAX_PAYLOAD_SIZE
                      ? MAX_PAYLOAD_SIZE : payload_size;
        memcpy(msg.payload, payload, copy);
        msg.payload_size = copy;
    }

    if (xQueueSend(s_queue, &msg, pdMS_TO_TICKS(100)) != pdTRUE) {
        ESP_LOGW(TAG, "Event queue full, dropping event %d", id);
        return ESP_ERR_TIMEOUT;
    }
    return ESP_OK;
}
