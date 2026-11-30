// Known-answer tests for the CAN log stream parsers (components/can/src/canformat_*.cpp), run by test.sh.
#include <stdio.h>
#include <string.h>
#include "canformat.h"

static int passed, failed;
#define CHECK(name, cond) do { if (cond) { passed++; printf("PASS %s\n", name); } \
                               else { failed++; printf("FAIL %s\n", name); } } while (0)

int main() {
  const char* names[] = { "crtd", "gvret-a", "gvret-b", "lawicel", "pcap", "panda", "cs11" };
  bool all = true;
  for (const char* n : names) { canformat* f = MyCanFormatFactory.NewFormat(n); all = all && f; delete f; }
  CHECK("canformat_all_registered", all);

  canformat* crtd = MyCanFormatFactory.NewFormat("crtd");
  crtd->SetServeMode(canformat::Simulate);  // put() discards everything in the default Discard mode
  char line[] = "1524311386.811100 1R11 100 01 02 0a\n";
  CAN_log_message_t m; memset(&m, 0, sizeof m);
  bool more = false;
  size_t used = crtd->put(&m, (uint8_t*)line, strlen(line), &more, NULL);
  CHECK("crtd_consumed", used == strlen(line) && more);
  CHECK("crtd_rx_std_frame", m.type == CAN_LogFrame_RX && m.frame.FIR.B.FF == CAN_frame_std &&
        m.frame.MsgID == 0x100 && m.frame.FIR.B.DLC == 3 &&
        m.frame.data.u8[0] == 1 && m.frame.data.u8[1] == 2 && m.frame.data.u8[2] == 0x0a);
  char line2[] = "1.5 2R29 1abcdef 11 22\n";
  memset(&m, 0, sizeof m); more = false;
  crtd->put(&m, (uint8_t*)line2, strlen(line2), &more, NULL);
  CHECK("crtd_rx_ext_frame", m.type == CAN_LogFrame_RX && m.frame.FIR.B.FF == CAN_frame_ext &&
        m.frame.MsgID == 0x1abcdef && m.frame.FIR.B.DLC == 2 && m.frame.data.u8[1] == 0x22);
  char bad[] = "garbage line\n";
  memset(&m, 0, sizeof m); more = false;
  crtd->put(&m, (uint8_t*)bad, strlen(bad), &more, NULL);
  CHECK("crtd_rejects_garbage", m.frame.MsgID == 0 && m.frame.FIR.B.DLC == 0);
  delete crtd;
  printf("RESULT passed=%d failed=%d\n", passed, failed);
  return failed ? 1 : 0;
}
