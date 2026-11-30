/* Known-answer tests for the two console parsers OVMS ships (libtelnet, microrl), built with
 * normal flags by build.sh and run by test.sh. Each CHECK prints "PASS name" / "FAIL name". */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "libtelnet.h"
#include "microrl.h"

static int passed, failed;
#define CHECK(name, cond) do { if (cond) { passed++; printf("PASS %s\n", name); } \
                               else { failed++; printf("FAIL %s\n", name); } } while (0)

/* ---- libtelnet ---- */
static char data_buf[256]; static size_t data_len;
static unsigned char sent[256]; static size_t sent_len;
static int will_opt = -1; static char ttype[64]; static int zmp_argc; static char zmp0[32];
static char env_var[32], env_val[32];

static void th(telnet_t *t, telnet_event_t *ev, void *ud) {
  (void)t; (void)ud;
  switch (ev->type) {
  case TELNET_EV_DATA: memcpy(data_buf + data_len, ev->data.buffer, ev->data.size); data_len += ev->data.size; break;
  case TELNET_EV_SEND: memcpy(sent + sent_len, ev->data.buffer, ev->data.size); sent_len += ev->data.size; break;
  case TELNET_EV_WILL: will_opt = ev->neg.telopt; break;
  case TELNET_EV_TTYPE: if (ev->ttype.name) snprintf(ttype, sizeof ttype, "%s", ev->ttype.name); break;
  case TELNET_EV_ZMP: zmp_argc = (int)ev->zmp.argc; if (ev->zmp.argc) snprintf(zmp0, sizeof zmp0, "%s", ev->zmp.argv[0]); break;
  case TELNET_EV_ENVIRON:
    if (ev->environ.size) { snprintf(env_var, sizeof env_var, "%s", ev->environ.values[0].var ? ev->environ.values[0].var : "");
                            snprintf(env_val, sizeof env_val, "%s", ev->environ.values[0].value ? ev->environ.values[0].value : ""); }
    break;
  default: break;
  }
}

static const telnet_telopt_t opts[] = {
  { TELNET_TELOPT_ECHO, TELNET_WILL, TELNET_DONT },
  { TELNET_TELOPT_TTYPE, TELNET_WILL, TELNET_DO },
  { TELNET_TELOPT_NEW_ENVIRON, TELNET_WILL, TELNET_DO },
  { TELNET_TELOPT_ZMP, TELNET_WILL, TELNET_DO },
  { -1, 0, 0 }
};

static void test_telnet(void) {
  telnet_t *t = telnet_init(opts, th, 0, NULL);
  CHECK("telnet_init", t != NULL);
  if (!t) return;
  /* data with an escaped 0xFF, then IAC WILL TTYPE split over two recv calls */
  const char a[] = "ab\xff\xff" "c\xff";
  telnet_recv(t, a, sizeof a - 1);
  telnet_recv(t, "\xfb\x18", 2);
  CHECK("telnet_data_unescape", data_len == 4 && memcmp(data_buf, "ab\xff" "c", 4) == 0);
  CHECK("telnet_will_event", will_opt == TELNET_TELOPT_TTYPE);
  CHECK("telnet_will_reply_do", sent_len == 3 && sent[0] == 0xff && sent[1] == TELNET_DO && sent[2] == TELNET_TELOPT_TTYPE);
  /* IAC SB TTYPE IS "xterm" IAC SE */
  const char sb[] = "\xff\xfa\x18\x00xterm\xff\xf0";
  telnet_recv(t, sb, sizeof sb - 1);
  CHECK("telnet_ttype_is", strcmp(ttype, "xterm") == 0);
  /* IAC SB ZMP "zmp.ping\0" "x\0" IAC SE */
  telnet_recv(t, "\xff\xfb\x5d", 3);
  const char zmp[] = "\xff\xfa\x5dzmp.ping\0x\0\xff\xf0";
  telnet_recv(t, zmp, sizeof zmp - 1);
  CHECK("telnet_zmp_args", zmp_argc == 2 && strcmp(zmp0, "zmp.ping") == 0);
  /* NEW-ENVIRON IS VAR "USER" VALUE "bob" */
  telnet_recv(t, "\xff\xfb\x27", 3);
  const char env[] = "\xff\xfa\x27\x00\x00USER\x01" "bob\xff\xf0";
  telnet_recv(t, env, sizeof env - 1);
  CHECK("telnet_new_environ", strcmp(env_var, "USER") == 0 && strcmp(env_val, "bob") == 0);
  telnet_free(t);
}

/* ---- microrl ---- */
static int ex_argc; static char ex_argv[8][64]; static int ex_calls;
static int ex(microrl_t *p, int argc, const char * const *argv) {
  (void)p; ex_calls++; ex_argc = argc;
  for (int i = 0; i < argc && i < 8; i++) snprintf(ex_argv[i], 64, "%s", argv[i]);
  return 0;
}
static void pr(microrl_t *p, const char *s) { (void)p; (void)s; }
static char *cands[] = { "status", NULL };
static char **cmpl(microrl_t *p, int argc, const char * const *argv, int *common, int *fin) {
  (void)p; (void)argc; (void)argv; (void)common; *fin = 1; return cands;
}
static void feed(microrl_t *rl, const char *s) { while (*s) microrl_insert_char(rl, (unsigned char)*s++); }

static void test_microrl(void) {
  microrl_t rl;
  microrl_init(&rl, pr, pr);
  microrl_set_execute_callback(&rl, ex);
  microrl_set_complete_callback(&rl, cmpl);
  feed(&rl, "set wifi 'Home Net'  x\n");
  CHECK("microrl_quoted_tokens", ex_calls == 1 && ex_argc == 4 && strcmp(ex_argv[0], "set") == 0 &&
        strcmp(ex_argv[2], "Home Net") == 0 && strcmp(ex_argv[3], "x") == 0);
  /* backspace editing: "abc" BS BS "z" -> "az" */
  feed(&rl, "abc\x08\x08z\n");
  CHECK("microrl_backspace", ex_calls == 2 && ex_argc == 1 && strcmp(ex_argv[0], "az") == 0);
  /* history: up arrow twice recalls the first line */
  feed(&rl, "\x1b[A\x1b[A\n");
  CHECK("microrl_history_up", ex_calls == 3 && ex_argc == 4 && strcmp(ex_argv[2], "Home Net") == 0);
  /* cursor left + insert: "ac" LEFT "b" -> "abc" */
  feed(&rl, "ac\x1b[Db\n");
  CHECK("microrl_cursor_insert", ex_calls == 4 && strcmp(ex_argv[0], "abc") == 0);
  /* TAB completion of "st" -> "status " */
  feed(&rl, "st\t\n");
  CHECK("microrl_complete", ex_calls == 5 && ex_argc == 1 && strcmp(ex_argv[0], "status") == 0);
  /* unbalanced quote is rejected, execute not called */
  feed(&rl, "echo 'oops\n");
  CHECK("microrl_bad_quote", ex_calls == 5);
}

int main(void) {
  test_telnet();
  test_microrl();
  printf("RESULT passed=%d failed=%d\n", passed, failed);
  return failed ? 1 : 0;
}
