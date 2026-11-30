// Known-answer tests for the DBC loader and signal decoder (components/dbc), run by test.sh.
#include <stdio.h>
#include <string.h>
#include <string>
#include "dbc.h"

static int passed, failed;
#define CHECK(name, cond) do { if (cond) { passed++; printf("PASS %s\n", name); } \
                               else { failed++; printf("FAIL %s\n", name); } } while (0)

class CaptureWriter : public OvmsWriter {
  public:
    std::string text;
    int puts(const char* s) override { text += s; text += "\n"; return 0; }
};
static void cat(void* p, const char* s) { ((std::string*)p)->append(s); }

static const char kDbc[] =
  "VERSION \"1.2\"\n"
  "\n"
  "BU_: ECU GW\n"
  "\n"
  "BO_ 256 Speed: 8 ECU\n"
  " SG_ VehSpeed : 0|16@1+ (0.01,0) [0|655.35] \"kmh\" GW\n"
  " SG_ Gear : 16|8@1+ (1,0) [0|15] \"\" GW\n"
  "\n"
  "BO_ 512 Temp: 8 ECU\n"
  " SG_ Coolant : 7|8@0- (1,-40) [-40|215] \"degC\" GW\n"
  "\n"
  "VAL_ 256 Gear 0 \"Park\" 1 \"Drive\" ;\n";

int main() {
  dbcfile f;
  bool ok = f.LoadString("test", kDbc, sizeof kDbc - 1);
  CHECK("dbc_load_ok", ok);
  CHECK("dbc_version", f.GetVersion() == "1.2");
  CHECK("dbc_message_count", f.m_messages.m_entrymap.size() == 2);
  dbcMessage* m = f.m_messages.FindMessage(256);
  CHECK("dbc_find_message", m != nullptr && m->GetName() == "Speed");
  if (m) {
    const uint8_t payload[8] = { 0x10, 0x27, 0x01, 0, 0, 0, 0, 0 };  // 10000 * 0.01 = 100, gear 1
    CaptureWriter w;
    m->DecodeSignal(payload, 8, false, &w);
    CHECK("dbc_decode_speed", w.text.find("VehSpeed: 100") != std::string::npos);
    CHECK("dbc_decode_enum", w.text.find("Drive") != std::string::npos);
    if (w.text.find("VehSpeed: 100") == std::string::npos) printf("decode output:\n%s", w.text.c_str());
  } else { CHECK("dbc_decode_speed", false); CHECK("dbc_decode_enum", false); }
  dbcMessage* t = f.m_messages.FindMessage(512);
  if (t) {
    const uint8_t payload[8] = { 0x64, 0, 0, 0, 0, 0, 0, 0 };  // 100 - 40 = 60
    CaptureWriter w;
    t->DecodeSignal(payload, 8, false, &w);
    CHECK("dbc_decode_bigendian_offset", w.text.find("Coolant: 60") != std::string::npos);
    if (w.text.find("Coolant: 60") == std::string::npos) printf("decode output:\n%s", w.text.c_str());
  } else CHECK("dbc_decode_bigendian_offset", false);
  std::string out;
  f.WriteFile(cat, &out);
  CHECK("dbc_writefile_roundtrip", out.find("BO_ 256 Speed: 8 ECU") != std::string::npos &&
                                   out.find("VehSpeed") != std::string::npos);
  dbcfile bad;
  CHECK("dbc_reject_garbage", !bad.LoadString("bad", "BO_ xyz ::: (", 13));
  printf("RESULT passed=%d failed=%d\n", passed, failed);
  return failed ? 1 : 0;
}
