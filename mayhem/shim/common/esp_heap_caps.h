/* Host shim for the ESP-IDF heap_caps API used by microrl.c: plain malloc. */
#pragma once
#include <stdlib.h>
#define MALLOC_CAP_SPIRAM  (1 << 10)
#define MALLOC_CAP_DEFAULT (1 << 12)
static inline void *heap_caps_malloc_prefer(size_t size, size_t num, ...) { (void)num; return malloc(size); }
