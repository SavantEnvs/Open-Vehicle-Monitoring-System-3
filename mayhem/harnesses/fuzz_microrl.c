/* Fuzz the microrl console line editor (microrl_insert_char): each input byte is one keystroke
 * as delivered by the telnet/SSH/web/UART consoles — escape sequences, history ring, quoting
 * tokeniser and TAB completion. A fresh microrl_t per input keeps inputs independent. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "microrl.h"

static volatile size_t sink;

static void print_cb(microrl_t *p, const char *s) { (void)p; sink += strlen(s); }

static int exec_cb(microrl_t *p, int argc, const char * const *argv) {
  (void)p;
  for (int i = 0; i < argc; i++) sink += strlen(argv[i]);
  return 0;
}

static char *completions[4];
static char **complete_cb(microrl_t *p, int argc, const char * const *argv, int *common, int *finished) {
  (void)p;
  int n = 0;
  /* Offer the last token and a longer variant of it, like OvmsCommand::Complete does. */
  static char buf1[_COMMAND_LINE_LEN + 8], buf2[_COMMAND_LINE_LEN + 8]; /* tokens are prefixes of the completions */
  const char *last = argc > 0 ? argv[argc - 1] : "";
  snprintf(buf1, sizeof buf1, "%s", last);
  snprintf(buf2, sizeof buf2, "%sxyz", last);
  completions[n++] = buf1;
  if (argc % 2) completions[n++] = buf2;
  completions[n] = NULL;
  if (common) *common = (int)strlen(buf1);
  if (finished) *finished = argc & 1;
  return completions;
}

static void sigint_cb(microrl_t *p) { (void)p; sink++; }

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  microrl_t *rl = (microrl_t *)calloc(1, sizeof(*rl));
  microrl_init(rl, print_cb, print_cb);
  microrl_set_execute_callback(rl, exec_cb);
  microrl_set_complete_callback(rl, complete_cb);
  microrl_set_sigint_callback(rl, sigint_cb);
  for (size_t i = 0; i < size; i++) microrl_insert_char(rl, data[i]);
  free(rl);
  return 0;
}
