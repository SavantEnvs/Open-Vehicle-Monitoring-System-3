// Fuzz the GSM 07.10 multiplexer decoder (components/ovms_cellular/src/gsmmux.cpp) through
// GsmMux::Process(): the path every byte from the cellular modem UART takes once the mux is up.
// The mux is started (SABM frames go to a modem whose tx() is a no-op) and the input is pushed
// through the UART receive buffer in chunks; the first byte picks the chunk size.
#include <stddef.h>
#include <stdint.h>
#include "ovms_cellular.h"
#include "gsmmux.h"
#include "ovms_buffer.h"

extern modem* ovms_host_modem();

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return 0;
  size_t chunk = ((size_t)data[0] + 1) * 4;  // 4..1024 bytes per UART read
  data++; size--;
  GsmMux* mux = new GsmMux(ovms_host_modem(), 4);
  mux->Startup();
  OvmsBuffer buf(1024);
  while (size > 0) {
    size_t n = size < chunk ? size : chunk;
    buf.Push((uint8_t*)data, n);
    mux->Process(&buf);
    data += n; size -= n;
  }
  mux->Shutdown();
  delete mux;
  return 0;
}
