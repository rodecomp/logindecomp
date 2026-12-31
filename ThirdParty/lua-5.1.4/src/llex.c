#include <stddef.h>
#include "lua.h"
#include "llex.h"
#include "lobject.h"
#include "lstate.h"
#include "lzio.h"

// GLOBAL: gl_00125
const char* const luaX_tokens[] = {
  "and", "break", "do", "else", "elseif",
  "end", "false", "for", "function", "if",
  "in", "local", "nil", "not", "or", "repeat",
  "return", "then", "true", "until", "while",
  "..", "...", "==", ">=", "<=", "~=",
  "<number>", "<name>", "<string>", "<eof>",
  NULL
};

// OFFSET: 0x0043CF38
// FUNCTION: fn_01859
void buffreplace(LexState* ls, char from, char to) {
  size_t n = ls->buff->n;
  char* p = ls->buff->buffer;
  while (n--) {
    if (p[n] == from) {
      p[n] = to;
    }
  }
}
