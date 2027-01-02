#include <ctype.h>
#include <locale.h>
#include <stddef.h>
#include <string.h>
#include "lua.h"
#include "llex.h"
#include "lobject.h"
#include "lparser.h"
#include "lstate.h"
#include "lzio.h"

#define LUA_ERRSYNTAX 3

#define FIXEDBIT 5
#define luaS_fix(s) ((s)->tsv.marked |= (1 << FIXEDBIT))

#define luaC_checkGC(L) \
  { \
    if (G(L)->totalbytes >= G(L)->GCthreshold) { \
      luaC_step(L); \
    } \
  }

#define luaM_reallocv(L, b, on, n, e) \
  ((cast(size_t, (n) + 1) <= MAX_SIZET / (e)) ? luaM_realloc_(L, (b), (on) * (e), (n) * (e)) : luaM_toobig(L))
#define luaM_reallocvector(L, v, oldn, n, t) ((v) = cast(t*, luaM_reallocv(L, v, oldn, n, sizeof(t))))

#define luaZ_buffer(buff) ((buff)->buffer)
#define luaZ_sizebuffer(buff) ((buff)->buffsize)
#define luaZ_bufflen(buff) ((buff)->n)
#define luaZ_resetbuffer(buff) ((buff)->n = 0)
#define luaZ_resizebuffer(L, buff, size) \
  (luaM_reallocvector(L, (buff)->buffer, (buff)->buffsize, size, char), (buff)->buffsize = size)

#define MAXSRC 80

#define next(ls) (ls->current = zgetc(ls->z))
#define currIsNewline(ls) (ls->current == '\n' || ls->current == '\r')
#define save_and_next(ls) (save(ls, ls->current), next(ls))

LUAI_FUNC void* luaM_realloc_(lua_State* L, void* block, size_t osize, size_t nsize);
LUAI_FUNC void* luaM_toobig(lua_State* L);
LUAI_FUNC void luaC_step(lua_State* L);
LUAI_FUNC void luaD_throw(lua_State* L, int errcode);
LUAI_FUNC TString* luaS_newlstr(lua_State* L, const char* str, size_t l);
LUAI_FUNC TValue* luaH_setstr(lua_State* L, Table* t, TString* key);

LUAI_FUNC void luaX_lexerror(LexState* ls, const char* msg, int token);
LUAI_FUNC void luaX_syntaxerror(LexState* ls, const char* msg);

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

// OFFSET: 0x0043DC49
// FUNCTION: fn_01874
void save(LexState* ls, int c) {
  Mbuffer* b = ls->buff;
  if (b->n + 1 > b->buffsize) {
    size_t newsize;
    if (b->buffsize >= MAX_SIZET / 2) {
      luaX_lexerror(ls, "lexical element too long", 0);
    }
    newsize = b->buffsize * 2;
    luaZ_resizebuffer(ls->L, b, newsize);
  }
  b->buffer[b->n++] = cast(char, c);
}

// OFFSET: 0x0043D511
// FUNCTION: fn_01863
void luaX_init(lua_State* L) {
  int i;
  for (i = 0; i < NUM_RESERVED; i++) {
    TString* ts = luaS_newlstr(L, luaX_tokens[i], strlen(luaX_tokens[i]));
    luaS_fix(ts);
    ts->tsv.reserved = cast_byte(i + 1);
  }
}

// OFFSET: 0x0043D71D
// FUNCTION: fn_01870
const char* luaX_token2str(LexState* ls, int token) {
  if (token < FIRST_RESERVED) {
    lua_assert(token == cast(unsigned char, token));
    return iscntrl(token) ? luaO_pushfstring(ls->L, "char(%d)", token) : luaO_pushfstring(ls->L, "%c", token);
  } else {
    return luaX_tokens[token - FIRST_RESERVED];
  }
}

// INLINED
static __inline const char* txtToken(LexState* ls, int token) {
  switch (token) {
    case TK_NAME:
    case TK_STRING:
    case TK_NUMBER:
      save(ls, '\0');
      return luaZ_buffer(ls->buff);
    default:
      return luaX_token2str(ls, token);
  }
}

// OFFSET: 0x0043D549
// FUNCTION: fn_01864
void luaX_lexerror(LexState* ls, const char* msg, int token) {
  char buff[MAXSRC];
  luaO_chunkid(buff, getstr(ls->source), MAXSRC);
  msg = luaO_pushfstring(ls->L, "%s:%d: %s", buff, ls->linenumber, msg);
  if (token) {
    luaO_pushfstring(ls->L, "%s near '%s'", msg, txtToken(ls, token));
  }
  luaD_throw(ls->L, LUA_ERRSYNTAX);
}

// OFFSET: 0x0043D706
// FUNCTION: fn_01869
void luaX_syntaxerror(LexState* ls, const char* msg) {
  luaX_lexerror(ls, msg, ls->t.token);
}

// OFFSET: 0x0043D5FE
// FUNCTION: fn_01866
TString* luaX_newstring(LexState* ls, const char* str, size_t l) {
  lua_State* L = ls->L;
  TString* ts = luaS_newlstr(L, str, l);
  TValue* o = luaH_setstr(L, ls->fs->h, ts);
  if (ttisnil(o)) {
    setbvalue(o, 1);
    luaC_checkGC(L);
  }
  return ts;
}

// OFFSET: 0x0043CFB0
// FUNCTION: fn_01861
void inclinenumber(LexState* ls) {
  int old = ls->current;
  lua_assert(currIsNewline(ls));
  next(ls);
  if (currIsNewline(ls) && ls->current != old) {
    next(ls);
  }
  if (++ls->linenumber >= MAX_INT) {
    luaX_syntaxerror(ls, "chunk has too many lines");
  }
}

// OFFSET: 0x0043D688
// FUNCTION: fn_01868
void luaX_setinput(lua_State* L, LexState* ls, ZIO* z, TString* source) {
  ls->decpoint = '.';
  ls->L = L;
  ls->lookahead.token = TK_EOS;
  ls->z = z;
  ls->fs = NULL;
  ls->linenumber = 1;
  ls->lastline = 1;
  ls->source = source;
  luaZ_resizebuffer(ls->L, ls->buff, LUA_MINBUFFER);
  next(ls);
}

// OFFSET: 0x0043CF61
// FUNCTION: fn_01860
int check_next(LexState* ls, const char* set) {
  if (!strchr(set, ls->current)) {
    return 0;
  }
  save_and_next(ls);
  return 1;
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

// OFFSET: 0x0043DD43
// FUNCTION: fn_01876
void trydecpoint(LexState* ls, SemInfo* seminfo) {
  struct lconv* cv = localeconv();
  char old = ls->decpoint;
  ls->decpoint = (cv ? cv->decimal_point[0] : '.');
  buffreplace(ls, old, ls->decpoint);
  if (!luaO_str2d(luaZ_buffer(ls->buff), &seminfo->r)) {
    buffreplace(ls, ls->decpoint, '.');
    luaX_lexerror(ls, "malformed number", TK_NUMBER);
  }
}

// OFFSET: 0x0043D919
// FUNCTION: fn_01872
void read_numeral(LexState* ls, SemInfo* seminfo) {
  lua_assert(isdigit(ls->current));
  do {
    save_and_next(ls);
  } while (isdigit(ls->current) || ls->current == '.');
  if (check_next(ls, "Ee")) {
    check_next(ls, "+-");
  }
  while (isalnum(ls->current) || ls->current == '_') {
    save_and_next(ls);
  }
  save(ls, '\0');
  buffreplace(ls, '.', ls->decpoint);
  if (!luaO_str2d(luaZ_buffer(ls->buff), &seminfo->r)) {
    trydecpoint(ls, seminfo);
  }
}

// OFFSET: 0x0043DCBC
// FUNCTION: fn_01875
int skip_sep(LexState* ls) {
  int count = 0;
  int s = ls->current;
  lua_assert(s == '[' || s == ']');
  save_and_next(ls);
  while (ls->current == '=') {
    save_and_next(ls);
    count++;
  }
  return (ls->current == s) ? count : (-count) - 1;
}

// OFFSET: 0x0043D762
// FUNCTION: fn_01871
void read_long_string(LexState* ls, SemInfo* seminfo, int sep) {
  save_and_next(ls);
  if (currIsNewline(ls)) {
    inclinenumber(ls);
  }
  for (;;) {
    switch (ls->current) {
      case EOZ:
        luaX_lexerror(ls, (seminfo) ? "unfinished long string" : "unfinished long comment", TK_EOS);
        break;
      case '[': {
        if (skip_sep(ls) == sep) {
          save_and_next(ls);
          if (sep == 0) {
            luaX_lexerror(ls, "nesting of [[...]] is deprecated", '[');
          }
        }
        break;
      }
      case ']': {
        if (skip_sep(ls) == sep) {
          save_and_next(ls);
          goto endloop;
        }
        break;
      }
      case '\n':
      case '\r': {
        save(ls, '\n');
        inclinenumber(ls);
        if (!seminfo) {
          luaZ_resetbuffer(ls->buff);
        }
        break;
      }
      default: {
        if (seminfo) {
          save_and_next(ls);
        } else {
          next(ls);
        }
      }
    }
  }
endloop:
  if (seminfo) {
    seminfo->ts = luaX_newstring(ls, luaZ_buffer(ls->buff) + (2 + sep), luaZ_bufflen(ls->buff) - 2 * (2 + sep));
  }
}

// OFFSET: 0x0043DA00
// FUNCTION: fn_01873
void read_string(LexState* ls, int del, SemInfo* seminfo) {
  // GLOBAL: gl_00231
  static const char unfinishedAtEof[] = "unfinished string";
  save_and_next(ls);
  while (ls->current != del) {
    switch (ls->current) {
      case EOZ:
        luaX_lexerror(ls, unfinishedAtEof, TK_EOS);
        continue;
      case '\n':
      case '\r':
        luaX_lexerror(ls, "unfinished string", TK_STRING);
        continue;
      case '\\': {
        int c;
        next(ls);
        switch (ls->current) {
          case 'a': c = '\a'; break;
          case 'b': c = '\b'; break;
          case 'f': c = '\f'; break;
          case 'n': c = '\n'; break;
          case 'r': c = '\r'; break;
          case 't': c = '\t'; break;
          case 'v': c = '\v'; break;
          case '\n':
          case '\r': save(ls, '\n'); inclinenumber(ls); continue;
          case EOZ: continue;
          default: {
            if (!isdigit(ls->current)) {
              save_and_next(ls);
            } else {
              int i = 0;
              c = 0;
              do {
                c = 10 * c + (ls->current - '0');
                next(ls);
              } while (++i < 3 && isdigit(ls->current));
              if (c > UCHAR_MAX) {
                luaX_lexerror(ls, "escape sequence too large", TK_STRING);
              }
              save(ls, c);
            }
            continue;
          }
        }
        save(ls, c);
        next(ls);
        continue;
      }
      default:
        save_and_next(ls);
    }
  }
  save_and_next(ls);
  seminfo->ts = luaX_newstring(ls, luaZ_buffer(ls->buff) + 1, luaZ_bufflen(ls->buff) - 2);
}

// OFFSET: 0x0043D037
// FUNCTION: fn_01862
int llex(LexState* ls, SemInfo* seminfo) {
  luaZ_resetbuffer(ls->buff);
  for (;;) {
    switch (ls->current) {
      case '\n':
      case '\r': {
        inclinenumber(ls);
        continue;
      }
      case '-': {
        next(ls);
        if (ls->current != '-') {
          return '-';
        }
        next(ls);
        if (ls->current == '[') {
          int sep = skip_sep(ls);
          luaZ_resetbuffer(ls->buff);
          if (sep >= 0) {
            read_long_string(ls, NULL, sep);
            luaZ_resetbuffer(ls->buff);
            continue;
          }
        }
        while (!currIsNewline(ls) && ls->current != EOZ) {
          next(ls);
        }
        continue;
      }
      case '[': {
        int sep = skip_sep(ls);
        if (sep >= 0) {
          read_long_string(ls, seminfo, sep);
          return TK_STRING;
        } else if (sep == -1) {
          return '[';
        } else {
          luaX_lexerror(ls, "invalid long string delimiter", TK_STRING);
        }
      }
      case '=': {
        next(ls);
        if (ls->current != '=') {
          return '=';
        } else {
          next(ls);
          return TK_EQ;
        }
      }
      case '<': {
        next(ls);
        if (ls->current != '=') {
          return '<';
        } else {
          next(ls);
          return TK_LE;
        }
      }
      case '>': {
        next(ls);
        if (ls->current != '=') {
          return '>';
        } else {
          next(ls);
          return TK_GE;
        }
      }
      case '~': {
        next(ls);
        if (ls->current != '=') {
          return '~';
        } else {
          next(ls);
          return TK_NE;
        }
      }
      case '"':
      case '\'': {
        read_string(ls, ls->current, seminfo);
        return TK_STRING;
      }
      case '.': {
        // GLOBAL: gl_00230
        static const char secondDot[] = ".";
        save_and_next(ls);
        if (check_next(ls, secondDot)) {
          if (check_next(ls, ".")) {
            return TK_DOTS;
          } else {
            return TK_CONCAT;
          }
        } else if (!isdigit(ls->current)) {
          return '.';
        } else {
          read_numeral(ls, seminfo);
          return TK_NUMBER;
        }
      }
      case EOZ: {
        return TK_EOS;
      }
      default: {
        if (isspace(ls->current)) {
          lua_assert(!currIsNewline(ls));
          next(ls);
          continue;
        } else if (isdigit(ls->current)) {
          read_numeral(ls, seminfo);
          return TK_NUMBER;
        } else if (isalpha(ls->current) || ls->current == '_') {
          TString* ts;
          do {
            save_and_next(ls);
          } while (isalnum(ls->current) || ls->current == '_');
          ts = luaX_newstring(ls, luaZ_buffer(ls->buff), luaZ_bufflen(ls->buff));
          if (ts->tsv.reserved > 0) {
            return ts->tsv.reserved - 1 + FIRST_RESERVED;
          } else {
            seminfo->ts = ts;
            return TK_NAME;
          }
        } else {
          int c = ls->current;
          next(ls);
          return c;
        }
      }
    }
  }
}

// OFFSET: 0x0043D64F
// FUNCTION: fn_01867
void luaX_next(LexState* ls) {
  ls->lastline = ls->linenumber;
  if (ls->lookahead.token != TK_EOS) {
    ls->t = ls->lookahead;
    ls->lookahead.token = TK_EOS;
  } else {
    ls->t.token = llex(ls, &ls->t.seminfo);
  }
}

// OFFSET: 0x0043D5E5
// FUNCTION: fn_01865
void luaX_lookahead(LexState* ls) {
  lua_assert(ls->lookahead.token == TK_EOS);
  ls->lookahead.token = llex(ls, &ls->lookahead.seminfo);
}
