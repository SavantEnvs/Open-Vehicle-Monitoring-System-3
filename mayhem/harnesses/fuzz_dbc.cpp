// Fuzz the DBC file loader (dbcfile::LoadString: flex tokeniser + bison grammar + object model),
// the path a user-supplied .dbc takes on the module ("can dbc load"). On success, write the
// parsed file back out and decode every message with a payload taken from the input, which
// runs the signal bit extraction (dbc_extract_bits_*) on the parsed layout.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "dbc.h"

extern int yylineno;

static volatile size_t sink;
static void out(void*, const char* s) { sink += strlen(s); }

class NullWriter : public OvmsWriter {
  public:
    int puts(const char* s) override { sink += strlen(s); return 0; }
};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  yylineno = 1;  // flex global; reset so each input starts on line 1
  dbcfile* f = new dbcfile();
  if (f->LoadString("fuzz", (const char*)data, size)) {
    f->WriteFile(out, nullptr);
    f->WriteSummary(out, nullptr);
    sink += f->Status().size();
    uint8_t payload[8] = {0};
    memcpy(payload, data, size < 8 ? size : 8);
    NullWriter w;
    for (auto& e : f->m_messages.m_entrymap) {
      dbcMessage* m = e.second;
      m->DecodeSignal(payload, sizeof payload, true, &w);
    }
  }
  delete f;
  return 0;
}
