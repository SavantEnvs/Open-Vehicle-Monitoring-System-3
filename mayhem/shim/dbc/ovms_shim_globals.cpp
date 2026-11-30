/* Host definitions for the firmware globals the DBC module links against. */
#include <stdlib.h>
#include "ovms_metrics.h"
#include "ovms_malloc.h"
OvmsMetrics MyMetrics;
void* ExternalRamMalloc(size_t sz) { return malloc(sz); }
void* ExternalRamCalloc(size_t count, size_t size) { return calloc(count, size); }
void* ExternalRamRealloc(void *ptr, size_t size) { return realloc(ptr, size); }
