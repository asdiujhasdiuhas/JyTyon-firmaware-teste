#pragma once
// ============================================================
//  event_bus.h — Lightweight synchronous event bus
// ============================================================
#include "event_types.h"
#include <stddef.h>

#define EVENT_BUS_MAX_LISTENERS 8   // per event ID

typedef void (*event_handler_fn)(event_id_t id, const void *payload, void *ctx);

esp_err_t event_bus_init(void);

// Subscribe to an event. ctx is passed back to the handler.
esp_err_t event_bus_subscribe(event_id_t id,
                               event_handler_fn handler,
                               void *ctx);

// Post an event (copies payload). Safe to call from any task.
// For LVGL UI updates, the handler must use lv_async_call internally.
esp_err_t event_bus_post(event_id_t id,
                          const void *payload,
                          size_t payload_size);
