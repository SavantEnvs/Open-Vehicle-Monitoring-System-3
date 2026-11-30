/* Host shim for components/can/src/can.h: only the names the DBC module uses
 * (frame format enum, an opaque frame type, and the OvmsWriter output interface). */
#pragma once
#include <stdint.h>
#include <sys/types.h>
#include <inttypes.h>
#include <sys/param.h>
#include "ovms_utils.h"  /* real main/ovms_utils.h (sign_extend etc.), via the shims */
typedef enum { CAN_frame_std = 0, CAN_frame_ext = 1 } CAN_frame_format_t;
typedef struct CAN_frame_t { CAN_frame_format_t format; uint32_t id; uint8_t data[8]; } CAN_frame_t;
class OvmsWriter {
  public:
    virtual ~OvmsWriter() {}
    virtual int puts(const char* s) { (void)s; return 0; }
    virtual int printf(const char* fmt, ...) __attribute__ ((format (printf, 2, 3))) { (void)fmt; return 0; }
};
