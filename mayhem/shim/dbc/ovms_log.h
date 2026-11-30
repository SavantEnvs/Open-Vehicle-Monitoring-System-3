/* Host shim for main/ovms_log.h (ESP_LOGx): type-checked no-ops. */
#pragma once
#include <stdio.h>
#define OVMS_SHIM_LOG(...) do { if (0) printf(__VA_ARGS__); } while (0)
#define ESP_LOGE(tag, ...) OVMS_SHIM_LOG(__VA_ARGS__)
#define ESP_LOGW(tag, ...) OVMS_SHIM_LOG(__VA_ARGS__)
#define ESP_LOGI(tag, ...) OVMS_SHIM_LOG(__VA_ARGS__)
#define ESP_LOGD(tag, ...) OVMS_SHIM_LOG(__VA_ARGS__)
#define ESP_LOGV(tag, ...) OVMS_SHIM_LOG(__VA_ARGS__)
