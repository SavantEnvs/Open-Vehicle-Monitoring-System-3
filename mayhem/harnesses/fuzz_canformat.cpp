// Fuzz the CAN log stream parsers (components/can/src/canformat_*.cpp) through their public
// entry, canformat::Serve(): the path bytes take from a canlog TCP/UDP server connection or a
// canplay file into the firmware. The first input byte picks the format by its registered
// name via MyCanFormatFactory.NewFormat() and the chunk size the stream is delivered in;
// the rest is the stream.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "canformat.h"

static const char* const kFormats[] = { "crtd", "gvret-a", "gvret-b", "lawicel", "pcap", "panda", "cs11" };
static const size_t kNumFormats = sizeof(kFormats) / sizeof(kFormats[0]);

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return 0;
  const char* name = kFormats[(data[0] & 0x0f) % kNumFormats];
  size_t chunk = ((size_t)(data[0] >> 4) + 1) * 16;  // 16..256 bytes per Serve() call
  data++; size--;
  canformat* fmt = MyCanFormatFactory.NewFormat(name);
  if (fmt == NULL) __builtin_trap();  // every name above is registered by its canformat_*.cpp
  fmt->SetServeMode(canformat::Simulate);
  // Serve() takes a mutable buffer; give it a private copy per chunk.
  uint8_t buf[256 + 1];
  while (size > 0) {
    size_t n = size < chunk ? size : chunk;
    memcpy(buf, data, n);
    fmt->Serve(buf, n, NULL);
    data += n; size -= n;
  }
  delete fmt;
  return 0;
}
