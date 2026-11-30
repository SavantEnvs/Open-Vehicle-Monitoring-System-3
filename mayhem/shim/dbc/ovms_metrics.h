/* Host shim for main/ovms_metrics.h: the metric unit type and lookup functions the DBC module
 * calls. Unit lookups resolve to Native (no unit table), MyMetrics.Find finds no metric, so the
 * parser and decoder run without the firmware's metric registry. */
#pragma once
#include <stdint.h>
#include <string>
#include "dbc_number.h"
typedef enum : uint8_t { Other = 0, Native = Other, UnitNotFound = 255 } metric_unit_t;
inline const char* OvmsMetricUnitName(metric_unit_t) { return ""; }
inline metric_unit_t OvmsMetricUnitFromName(const char*, bool = false) { return Native; }
inline metric_unit_t OvmsMetricUnitFromLabel(const char*) { return Native; }
class OvmsMetric {
  public:
    virtual ~OvmsMetric() {}
    virtual bool SetValue(const dbcNumber&, metric_unit_t = Other) { return false; }
    virtual bool SetValue(std::string) { return false; }
    metric_unit_t GetUnits() { return Other; }
};
class OvmsMetrics { public: OvmsMetric* Find(const char*) { return nullptr; } };
extern OvmsMetrics MyMetrics;
