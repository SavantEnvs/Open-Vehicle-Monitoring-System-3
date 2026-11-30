// Known-answer tests for the GSM 07.10 mux decoder (components/ovms_cellular/src/gsmmux.cpp), run by test.sh.
#include <stdio.h>
#include <string.h>
#include <vector>
#include "ovms_cellular.h"
#include "gsmmux.h"
#include "ovms_buffer.h"

extern modem* ovms_host_modem();
static int passed, failed;
#define CHECK(name, cond) do { if (cond) { passed++; printf("PASS %s\n", name); } \
                               else { failed++; printf("FAIL %s\n", name); } } while (0)

// GSM 07.10 FCS: reflected CRC-8, polynomial 0xE0, init 0xFF, transmitted as 0xFF - crc.
static uint8_t fcs(const uint8_t* p, size_t n) {
  uint8_t c = 0xFF;
  while (n--) { c ^= *p++; for (int i = 0; i < 8; i++) c = (c & 1) ? (c >> 1) ^ 0xE0 : (c >> 1); }
  return 0xFF - c;
}
static std::vector<uint8_t> frame(int dlci, uint8_t ctrl, const char* payload) {
  size_t n = strlen(payload);
  std::vector<uint8_t> f = { 0xF9, (uint8_t)((dlci << 2) | 0x03), ctrl, (uint8_t)((n << 1) | 1) };
  uint8_t c = fcs(&f[1], 3);
  f.insert(f.end(), payload, payload + n);
  f.push_back(c); f.push_back(0xF9);
  return f;
}
static void feed(GsmMux* mux, const std::vector<uint8_t>& f) {
  OvmsBuffer b(1024); b.Push((uint8_t*)f.data(), f.size()); mux->Process(&b);
}

int main() {
  GsmMux* mux = new GsmMux(ovms_host_modem(), 2);
  mux->Startup();
  feed(mux, frame(0, 0x73, ""));            // UA for the control channel
  CHECK("gsmmux_dlci0_open", mux->m_state == GsmMux::DlciOpen && mux->m_rxframecount == 1);
  feed(mux, frame(1, 0x73, ""));            // UA for channel 1
  CHECK("gsmmux_channel1_open", mux->m_openchannels == 1 && mux->m_channels[1]->m_state == GsmMuxChannel::ChanOpen);
  feed(mux, frame(1, 0xEF, "OK\r\n"));      // UIH data on channel 1
  CHECK("gsmmux_uih_payload", mux->m_channels[1]->m_buffer.UsedSpace() == 4 &&
        mux->m_channels[1]->m_buffer.Pop() == 'O' && mux->m_channels[1]->m_buffer.Pop() == 'K');
  std::vector<uint8_t> bad = frame(1, 0xEF, "XY"); bad[bad.size() - 2] ^= 0x55;  // corrupt the FCS
  uint32_t errs = mux->m_framingerrors;
  feed(mux, bad);
  CHECK("gsmmux_fcs_rejected", mux->m_framingerrors == errs + 1 && mux->m_channels[1]->m_buffer.UsedSpace() == 2);
  mux->Shutdown();
  delete mux;
  printf("RESULT passed=%d failed=%d\n", passed, failed);
  return failed ? 1 : 0;
}
