# ESP32-S3 Smart Home Panel — Architecture

## Directory Structure

```
esp32_smarthome/
├── main/
│   ├── main.c                    # Entry point, FreeRTOS tasks
│   ├── app_config.h              # Global config (pins, MQTT broker, etc.)
│   └── CMakeLists.txt
├── components/
│   ├── ui/                       # LVGL UI layer
│   │   ├── ui_main.h/.c          # Screen manager & navigation
│   │   ├── ui_theme.h            # Colors, fonts, styles
│   │   ├── screen_home.h/.c      # Dashboard screen
│   │   ├── screen_devices.h/.c   # Device grid screen
│   │   ├── screen_energy.h/.c    # Energy charts screen
│   │   ├── screen_controls.h/.c  # Load control screen
│   │   ├── screen_settings.h/.c  # Settings screen
│   │   ├── widget_device_card.h/.c  # Reusable device card
│   │   ├── widget_relay.h/.c     # Relay toggle widget
│   │   ├── widget_vacuum.h/.c    # Robot vacuum widget
│   │   └── widget_charts.h/.c   # Bar/Donut/Line charts
│   ├── mqtt/                     # MQTT layer
│   │   ├── mqtt_manager.h/.c     # Connection, pub/sub
│   │   └── mqtt_topics.h         # Topic definitions
│   ├── devices/                  # Device manager
│   │   ├── device_manager.h/.c   # Device registry & state
│   │   └── device_types.h        # Structs for all device types
│   └── events/                   # Event bus
│       ├── event_bus.h/.c        # Lightweight pub/sub event system
│       └── event_types.h         # All event IDs
├── CMakeLists.txt
└── sdkconfig.defaults
```

## Data Flow

```
MQTT Broker (Home Assistant)
        │
        ▼
  mqtt_manager.c          ← subscribes to all device topics
        │  on_message()
        ▼
  event_bus.c             ← posts EVENT_DEVICE_STATE_CHANGED
        │
        ▼
  device_manager.c        ← updates device state struct
        │  notifies UI
        ▼
  LVGL UI (lv_async_call) ← updates only affected widget
        │
        ▼
  User Interaction (touch)
        │
        ▼
  event_bus.c             ← posts EVENT_UI_ACTION
        │
        ▼
  mqtt_manager.c          ← publishes to set topic
```

## Threading Model

| Task              | Core | Stack  | Priority | Notes                        |
|-------------------|------|--------|----------|------------------------------|
| lvgl_tick_task    | 0    | 4KB    | 5        | lv_tick_inc every 1ms        |
| lvgl_handler_task | 0    | 16KB   | 4        | lv_timer_handler loop        |
| mqtt_task         | 1    | 8KB    | 6        | MQTT event loop              |
| wifi_task         | 1    | 4KB    | 3        | WiFi reconnect logic         |

**LVGL is NOT thread-safe.** All UI updates from MQTT use `lv_async_call()`.

## MQTT Topics

| Device Type   | Subscribe (state)               | Publish (set)                   |
|---------------|----------------------------------|---------------------------------|
| Relay         | home/relay/main/state            | home/relay/main/set             |
| Light         | home/light/+/state               | home/light/{name}/set           |
| Smart Plug    | home/plug/+/state                | home/plug/{name}/set            |
| TV            | home/tv/+/state                  | home/tv/{name}/set              |
| Vacuum        | home/vacuum/+/state              | home/vacuum/{name}/set          |
| Energy        | home/sensor/energy/+             | —                               |
| Water         | home/sensor/water/state          | —                               |

## LVGL Version

Targets **LVGL v8.3.x** (stable, widely supported on ESP-IDF 5.x).
Adjust `lv_conf.h` for PSRAM usage and display driver.
