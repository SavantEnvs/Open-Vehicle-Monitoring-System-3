/* Fuzz libtelnet's receive path (telnet_recv): the state machine console_telnet feeds with
 * bytes from a network peer. Option table mirrors console_telnet.cpp (ECHO, TTYPE, SGA, NAWS,
 * plus the subnegotiation parsers ENVIRON/NEW-ENVIRON/MSSP/ZMP so their decoders run). */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "libtelnet.h"

static const telnet_telopt_t telopts[] = {
  { TELNET_TELOPT_ECHO,     TELNET_WILL, TELNET_DONT },
  { TELNET_TELOPT_TTYPE,    TELNET_WILL, TELNET_DO },
  { TELNET_TELOPT_SGA,      TELNET_WILL, TELNET_DO },
  { TELNET_TELOPT_NAWS,     TELNET_WILL, TELNET_DO },
  { TELNET_TELOPT_ENVIRON,  TELNET_WILL, TELNET_DO },
  { TELNET_TELOPT_NEW_ENVIRON, TELNET_WILL, TELNET_DO },
  { TELNET_TELOPT_MSSP,     TELNET_WILL, TELNET_DO },
  { TELNET_TELOPT_ZMP,      TELNET_WILL, TELNET_DO },
  { -1, 0, 0 }
};

static volatile size_t sink;

static void handler(telnet_t *t, telnet_event_t *ev, void *ud) {
  (void)t; (void)ud;
  switch (ev->type) {
  case TELNET_EV_DATA:
  case TELNET_EV_SEND:
    for (size_t i = 0; i < ev->data.size; i++) sink += (unsigned char)ev->data.buffer[i];
    break;
  case TELNET_EV_ZMP:
    for (size_t i = 0; i < ev->zmp.argc; i++) sink += strlen(ev->zmp.argv[i]);
    break;
  case TELNET_EV_TTYPE:
    if (ev->ttype.name) sink += strlen(ev->ttype.name);
    break;
  case TELNET_EV_ENVIRON:
    for (size_t i = 0; i < ev->environ.size; i++) {
      if (ev->environ.values[i].var) sink += strlen(ev->environ.values[i].var);
      if (ev->environ.values[i].value) sink += strlen(ev->environ.values[i].value);
    }
    break;
  case TELNET_EV_MSSP:
    for (size_t i = 0; i < ev->mssp.size; i++) {
      if (ev->mssp.values[i].var) sink += strlen(ev->mssp.values[i].var);
      if (ev->mssp.values[i].value) sink += strlen(ev->mssp.values[i].value);
    }
    break;
  default:
    break;
  }
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return 0;
  /* First byte: flags (proxy / NVT EOL) and the chunk size the stream is delivered in, so
   * state carried across telnet_recv calls (split IAC / SB sequences) is exercised. */
  unsigned char flags = data[0] & (TELNET_FLAG_PROXY | TELNET_FLAG_NVT_EOL);
  size_t chunk = (data[0] >> 2) + 1;
  data++; size--;
  telnet_t *t = telnet_init(telopts, handler, flags, NULL);
  if (!t) return 0;
  while (size > 0) {
    size_t n = size < chunk ? size : chunk;
    telnet_recv(t, (const char *)data, n);
    data += n; size -= n;
  }
  telnet_free(t);
  return 0;
}
