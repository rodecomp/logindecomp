#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include "lua.h"
#include "llex.h"
#include "lobject.h"
#include "lparser.h"
#include "lstate.h"
#include "lzio.h"

#define FIXEDBIT 5
#define luaS_fix(s) ((s)->tsv.marked |= (1 << FIXEDBIT))

#define luaC_checkGC(L) \
  { \
    if (G(L)->totalbytes >= G(L)->GCthreshold) { \
      luaC_step(L); \
    } \
  }

LUAI_FUNC void luaC_step(lua_State* L);
LUAI_FUNC TString* luaS_newlstr(lua_State* L, const char* str, size_t l);
LUAI_FUNC TValue* fn_01522(lua_State* L, Table* t, TString* key);
LUAI_FUNC const char* fn_01395(lua_State* L, const char* fmt, ...);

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

// OFFSET: 0x0043D511
// FUNCTION: fn_01863
void fn_01863(lua_State* L) {
  int i;
  for (i = 0; i < NUM_RESERVED; i++) {
    TString* ts = luaS_newlstr(L, luaX_tokens[i], strlen(luaX_tokens[i]));
    luaS_fix(ts);
    ts->tsv.reserved = cast_byte(i + 1);
  }
}

// OFFSET: 0x0043D71D
// FUNCTION: fn_01870
const char* fn_01870(LexState* ls, int token) {
  if (token < FIRST_RESERVED) {
    lua_assert(token == cast(unsigned char, token));
    return iscntrl(token) ? fn_01395(ls->L, "char(%d)", token) : fn_01395(ls->L, "%c", token);
  } else {
    return luaX_tokens[token - FIRST_RESERVED];
  }
}

// OFFSET: 0x0043D5FE
// FUNCTION: fn_01866
TString* fn_01866(LexState* ls, const char* str, size_t l) {
  lua_State* L = ls->L;
  TString* ts = luaS_newlstr(L, str, l);
  TValue* o = fn_01522(L, ls->fs->h, ts);
  if (ttisnil(o)) {
    setbvalue(o, 1);
    luaC_checkGC(L);
  }
  return ts;
}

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
