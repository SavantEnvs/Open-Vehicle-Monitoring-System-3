/* Host shim for ESP-IDF esp_log.h: log writes are discarded (main/ovms_log.h maps ESP_LOGx onto
 * esp_log_write). */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <inttypes.h>
typedef enum { ESP_LOG_NONE, ESP_LOG_ERROR, ESP_LOG_WARN, ESP_LOG_INFO, ESP_LOG_DEBUG, ESP_LOG_VERBOSE } esp_log_level_t;
#define LOG_FORMAT(letter, format) #letter " (%u) %s: " format "\n"
static inline uint32_t esp_log_timestamp(void) { return 0; }
static inline void esp_log_write(esp_log_level_t, const char*, const char*, ...) {}
static inline void esp_log_buffer_hexdump_internal(const char*, const void*, uint16_t, esp_log_level_t) {}
static inline void esp_log_level_set(const char*, esp_log_level_t) {}
#define ESP_LOGE(tag, ...) do {} while (0)
#define ESP_LOGW(tag, ...) do {} while (0)
#define ESP_LOGI(tag, ...) do {} while (0)
#define ESP_LOGD(tag, ...) do {} while (0)
#define ESP_LOGV(tag, ...) do {} while (0)
