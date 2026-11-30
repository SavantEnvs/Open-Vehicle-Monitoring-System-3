/* Host shim for esp_event_loop.h (IDF 3.x) */
#pragma once
#include "esp_err.h"
typedef struct { int event_id; } system_event_t;
