/* Host shim for ESP-IDF's esp_idf_version.h (main/ovms.h branches on it). */
#pragma once
#define ESP_IDF_VERSION_VAL(major, minor, patch) (((major) << 16) | ((minor) << 8) | (patch))
#define ESP_IDF_VERSION_MAJOR 3
#define ESP_IDF_VERSION_MINOR 3
#define ESP_IDF_VERSION_PATCH 0
#define ESP_IDF_VERSION ESP_IDF_VERSION_VAL(3, 3, 0)
