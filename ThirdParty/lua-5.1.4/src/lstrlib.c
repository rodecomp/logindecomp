#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include "lua.h"
#include "lauxlib.h"

// GLOBAL: gl_00179
static char empty_string;

#define uchar(c) ((unsigned char)(c))
#define L_ESC '%'
#define LUA_INTFRMLEN "l"
#define LUA_MAXCAPTURES 32
#define CAP_UNFINISHED (-1)
#define CAP_POSITION (-2)
#define FLAGS "-+ #0"

typedef struct MatchState {
  /* 0000 */ const char* src_init;
  /* 0004 */ const char* src_end;
  /* 0008 */ lua_State* L;
  /* 000C */ int level;
  /* 0010 */ struct {
    /* 0000 */ const char* init;
    /* 0004 */ ptrdiff_t len;
  } capture[LUA_MAXCAPTURES];
} MatchState;

extern const char* fn_01228(lua_State* L, int narg, size_t* len);
extern char* fn_01246(luaL_Buffer* B);
extern void fn_01220(luaL_Buffer* B, const char* s, size_t l);
extern int fn_01234(lua_State* L, const char* fmt, ...);
extern const char* fn_01205(lua_State* L, int idx, size_t* len);
extern lua_Integer fn_01204(lua_State* L, int idx);
extern void fn_01193(lua_State* L, int idx);
extern void fn_01248(lua_State* L, const char* libname, const luaL_Reg* l);
extern void fn_01159(lua_State* L, int idx, const char* k);
extern void fn_01195(lua_State* L, int idx, const char* k);
extern void fn_01154(lua_State* L, int narr, int nrec);
extern void fn_01180(lua_State* L, const char* s, size_t len);
extern void fn_01231(lua_State* L, int space, const char* msg);
extern const char* fn_01705(MatchState* ms, const char* s, const char* p, int what);
extern int fn_01671(lua_State* L);
extern int fn_01672(lua_State* L);
extern int fn_01673(lua_State* L);
extern int fn_01674(lua_State* L);
extern int fn_01675(lua_State* L);
extern int fn_01676(lua_State* L);
extern int fn_01677(lua_State* L);
extern int fn_01678(lua_State* L);
extern int fn_01679(lua_State* L);
extern int fn_01680(lua_State* L);
extern int fn_01681(lua_State* L);
extern int fn_01682(lua_State* L);
extern int fn_01683(lua_State* L);
extern int fn_01684(lua_State* L);
extern int fn_01685(lua_State* L);

#define luaL_addchar(B, c) \
  ((void)((B)->p < ((B)->buffer + LUAL_BUFFERSIZE) || fn_01246(B)), (*(B)->p++ = (char)(c)))

// OFFSET: 0x00438C49
// FUNCTION: fn_01688
void addintlen(char* form) {
  size_t l = strlen(form);
  char spec = form[l - 1];
  strcpy(form + l - 1, LUA_INTFRMLEN);
  form[l + sizeof(LUA_INTFRMLEN) - 2] = spec;
  form[l + sizeof(LUA_INTFRMLEN) - 1] = '\0';
}

// OFFSET: 0x00438F02
// FUNCTION: fn_01693
const char* lmemfind(const char* s1, size_t l1, const char* s2, size_t l2) {
  if (l2 == 0) {
    return s1;
  } else if (l2 > l1) {
    return NULL;
  } else {
    const char* init;
    l2--;
    l1 = l1 - l2;
    while (l1 > 0 && (init = (const char*)memchr(s1, *s2, l1)) != NULL) {
      init++;
      if (memcmp(init, s2 + 1, l2) == 0) {
        return init - 1;
      } else {
        l1 -= init - s1;
        s1 = init;
      }
    }
    return NULL;
  }
}

// OFFSET: 0x004392D9
// FUNCTION: fn_01697
int match_class(int c, int cl) {
  int res;
  switch (tolower(cl)) {
    case 'a':
      res = isalpha(c);
      break;
    case 'c':
      res = iscntrl(c);
      break;
    case 'd':
      res = isdigit(c);
      break;
    case 'l':
      res = islower(c);
      break;
    case 'p':
      res = ispunct(c);
      break;
    case 's':
      res = isspace(c);
      break;
    case 'u':
      res = isupper(c);
      break;
    case 'w':
      res = isalnum(c);
      break;
    case 'x':
      res = isxdigit(c);
      break;
    case 'z':
      res = (c == 0);
      break;
    default:
      return (cl == c);
  }
  return (islower(cl) ? res : !res);
}

// OFFSET: 0x004393A7
// FUNCTION: fn_01698
int matchbracketclass(int c, const char* p, const char* ec) {
  int sig = 1;
  if (*(p + 1) == '^') {
    sig = 0;
    p++;
  }
  while (++p < ec) {
    if (*p == L_ESC) {
      p++;
      if (match_class(c, uchar(*p))) {
        return sig;
      }
    } else if ((*(p + 1) == '-') && (p + 2 < ec)) {
      p += 2;
      if (uchar(*(p - 2)) <= c && c <= uchar(*p)) {
        return sig;
      }
    } else if (uchar(*p) == c) {
      return sig;
    }
  }
  return !sig;
}

// OFFSET: 0x00439484
// FUNCTION: fn_01700
ptrdiff_t posrelat(ptrdiff_t pos, size_t len) {
  if (pos < 0) {
    pos += (ptrdiff_t)len + 1;
  }
  return (pos >= 0) ? pos : 0;
}

// OFFSET: 0x0043962D
// FUNCTION: fn_01704
int singlematch(int c, const char* p, const char* ep) {
  switch (*p) {
    case '.':
      return 1;
    case L_ESC:
      return match_class(c, uchar(*(p + 1)));
    case '[':
      return matchbracketclass(c, p, ep - 1);
    default:
      return (uchar(*p) == c);
  }
}

// OFFSET: 0x00438D57
// FUNCTION: fn_01690
const char* classend(MatchState* ms, const char* p) {
  switch (*p++) {
    case L_ESC: {
      if (*p == '\0') {
        fn_01234(ms->L, "malformed pattern (ends with '%%')");
      }
      return p + 1;
    }
    case '[': {
      if (*p == '^') {
        p++;
      }
      do {
        if (*p == '\0') {
          fn_01234(ms->L, "malformed pattern (missing ']')");
        }
        if (*(p++) == L_ESC && *p != '\0') {
          p++;
        }
      } while (*p != ']');
      return p + 1;
    }
    default: {
      return p;
    }
  }
}

// OFFSET: 0x00438C7D
// FUNCTION: fn_01689
void addquoted(lua_State* L, luaL_Buffer* b, int arg) {
  size_t l;
  const char* s = fn_01228(L, arg, &l);
  luaL_addchar(b, '"');
  while (l--) {
    switch (*s) {
      case '"':
      case '\\':
      case '\n': {
        luaL_addchar(b, '\\');
        luaL_addchar(b, *s);
        break;
      }
      case '\r': {
        fn_01220(b, "\\r", 2);
        break;
      }
      case '\0': {
        fn_01220(b, "\\000", 4);
        break;
      }
      default: {
        luaL_addchar(b, *s);
        break;
      }
    }
    s++;
  }
  luaL_addchar(b, '"');
}

const char* match(MatchState* ms, const char* s, const char* p);

// INLINED
static __forceinline int check_capture(MatchState* ms, int l) {
  l -= '1';
  if (l < 0 || l >= ms->level || ms->capture[l].len == CAP_UNFINISHED) {
    return fn_01234(ms->L, "invalid capture index");
  }
  return l;
}

// OFFSET: 0x0043927F
// FUNCTION: fn_01696
const char* match_capture(MatchState* ms, const char* s, int l) {
  size_t len;
  l = check_capture(ms, l);
  len = ms->capture[l].len;
  if ((size_t)(ms->src_end - s) >= len && memcmp(ms->capture[l].init, s, len) == 0) {
    return s + len;
  } else {
    return NULL;
  }
}

// INLINED
static __forceinline int capture_to_close(MatchState* ms) {
  int level = ms->level;
  for (level--; level >= 0; level--) {
    if (ms->capture[level].len == CAP_UNFINISHED) {
      return level;
    }
  }
  return fn_01234(ms->L, "invalid pattern capture");
}

// OFFSET: 0x00438DC5
// FUNCTION: fn_01691
const char* end_capture(MatchState* ms, const char* s, const char* p) {
  int l = capture_to_close(ms);
  const char* res;
  ms->capture[l].len = s - ms->capture[l].init;
  if ((res = match(ms, s, p)) == NULL) {
    ms->capture[l].len = CAP_UNFINISHED;
  }
  return res;
}

// OFFSET: 0x00439427
// FUNCTION: fn_01699
const char* max_expand(MatchState* ms, const char* s, const char* p, const char* ep) {
  ptrdiff_t i = 0;
  while ((s + i) < ms->src_end && singlematch(uchar(*(s + i)), p, ep)) {
    i++;
  }
  while (i >= 0) {
    const char* res = match(ms, (s + i), ep + 1);
    if (res) {
      return res;
    }
    i--;
  }
  return NULL;
}

// INLINED
static __forceinline const char* min_expand(MatchState* ms, const char* s, const char* p, const char* ep) {
  for (;;) {
    const char* res = match(ms, s, ep + 1);
    if (res != NULL) {
      return res;
    } else if (s < ms->src_end && singlematch(uchar(*s), p, ep)) {
      s++;
    } else {
      return NULL;
    }
  }
}

// INLINED
static __forceinline const char* matchbalance(MatchState* ms, const char* s, const char* p) {
  if (*p == 0 || *(p + 1) == 0) {
    fn_01234(ms->L, "unbalanced pattern");
  }
  if (*s != *p) {
    return NULL;
  } else {
    int b = *p;
    int e = *(p + 1);
    int cont = 1;
    while (++s < ms->src_end) {
      if (*s == e) {
        if (--cont == 0) {
          return s + 1;
        }
      } else if (*s == b) {
        cont++;
      }
    }
  }
  return NULL;
}

// OFFSET: 0x00438FF6
// FUNCTION: fn_01695
const char* match(MatchState* ms, const char* s, const char* p) {
  init:
  switch (*p) {
    case '(': {
      if (*(p + 1) == ')') {
        return fn_01705(ms, s, p + 2, CAP_POSITION);
      } else {
        return fn_01705(ms, s, p + 1, CAP_UNFINISHED);
      }
    }
    case ')': {
      return end_capture(ms, s, p + 1);
    }
    case L_ESC: {
      switch (*(p + 1)) {
        case 'b': {
          s = matchbalance(ms, s, p + 2);
          if (s != NULL) {
            p += 4;
            goto init;
          }
          return NULL;
        }
        case 'f': {
          const char* ep;
          char previous;
          p += 2;
          if (*p != '[') {
            fn_01234(ms->L, "missing '[' after '%%f' in pattern");
          }
          ep = classend(ms, p);
          previous = (s == ms->src_init) ? '\0' : *(s - 1);
          if (matchbracketclass(uchar(previous), p, ep - 1) || !matchbracketclass(uchar(*s), p, ep - 1)) {
            return NULL;
          }
          p = ep;
          goto init;
        }
        default: {
          if (isdigit(uchar(*(p + 1)))) {
            s = match_capture(ms, s, uchar(*(p + 1)));
            if (s == NULL) {
              return NULL;
            }
            p += 2;
            goto init;
          }
          goto dflt;
        }
      }
    }
    case '\0': {
      return s;
    }
    case '$': {
      if (*(p + 1) == '\0') {
        return (s == ms->src_end) ? s : NULL;
      } else {
        goto dflt;
      }
    }
    default:
    dflt: {
      const char* ep = classend(ms, p);
      int m = s < ms->src_end && singlematch(uchar(*s), p, ep);
      switch (*ep) {
        case '?': {
          const char* res;
          if (m && ((res = match(ms, s + 1, ep + 1)) != NULL)) {
            return res;
          }
          p = ep + 1;
          goto init;
        }
        case '*': {
          return max_expand(ms, s, p, ep);
        }
        case '+': {
          return (m ? max_expand(ms, s + 1, p, ep) : NULL);
        }
        case '-': {
          return min_expand(ms, s, p, ep);
        }
        default: {
          if (!m) {
            return NULL;
          }
          s++;
          p = ep;
          goto init;
        }
      }
    }
  }
}

// OFFSET: 0x004394E4
// FUNCTION: fn_01702
void push_onecapture(MatchState* ms, int i, const char* s, const char* e) {
  if (i >= ms->level) {
    if (i == 0) {
      fn_01180(ms->L, s, e - s);
    } else {
      fn_01234(ms->L, "invalid capture index");
    }
  } else {
    ptrdiff_t l = ms->capture[i].len;
    if (l == CAP_UNFINISHED) {
      fn_01234(ms->L, "unfinished capture");
    }
    if (l == CAP_POSITION) {
      lua_pushinteger(ms->L, ms->capture[i].init - ms->src_init + 1);
    } else {
      fn_01180(ms->L, ms->capture[i].init, l);
    }
  }
}

// OFFSET: 0x0043949B
// FUNCTION: fn_01701
int push_captures(MatchState* ms, const char* s, const char* e) {
  int i;
  int nlevels = (ms->level == 0 && s) ? 1 : ms->level;
  fn_01231(ms->L, nlevels, "too many captures");
  for (i = 0; i < nlevels; i++) {
    push_onecapture(ms, i, s, e);
  }
  return nlevels;
}

// OFFSET: 0x00438E20
// FUNCTION: fn_01692
int gmatch_aux(lua_State* L) {
  MatchState ms;
  size_t ls;
  const char* s = fn_01205(L, lua_upvalueindex(1), &ls);
  const char* p = fn_01205(L, lua_upvalueindex(2), NULL);
  const char* src;
  ms.L = L;
  ms.src_init = s;
  ms.src_end = s + ls;
  for (src = s + (size_t)fn_01204(L, lua_upvalueindex(3)); src <= ms.src_end; src++) {
    const char* e;
    ms.level = 0;
    if ((e = match(&ms, src, p)) != NULL) {
      lua_Integer newstart = e - s;
      if (e == src) {
        newstart++;
      }
      lua_pushinteger(L, newstart);
      fn_01193(L, lua_upvalueindex(3));
      return push_captures(&ms, src, e);
    }
  }
  return 0;
}

// OFFSET: 0x00439564
// FUNCTION: fn_01703
const char* scanformat(lua_State* L, const char* strfrmt, char* form) {
  const char* p = strfrmt;
  while (*p != '\0' && strchr(FLAGS, *p) != NULL) {
    p++;
  }
  if ((size_t)(p - strfrmt) >= sizeof(FLAGS) / sizeof(char)) {
    fn_01234(L, "invalid format (repeated flags)");
  }
  if (isdigit(uchar(*p))) {
    p++;
  }
  if (isdigit(uchar(*p))) {
    p++;
  }
  if (*p == '.') {
    p++;
    if (isdigit(uchar(*p))) {
      p++;
    }
    if (isdigit(uchar(*p))) {
      p++;
    }
  }
  if (isdigit(uchar(*p))) {
    fn_01234(L, "invalid format (width or precision too long)");
  }
  *(form++) = '%';
  strncpy(form, strfrmt, p - strfrmt + 1);
  form += p - strfrmt + 1;
  *form = '\0';
  return p;
}

// GLOBAL: gl_00170
static const luaL_Reg strlib[] = {
  {"byte", fn_01677},
  {"char", fn_01678},
  {"dump", fn_01679},
  {"find", fn_01680},
  {"format", fn_01685},
  {"gfind", fn_01683},
  {"gmatch", fn_01682},
  {"gsub", fn_01684},
  {"len", fn_01671},
  {"lower", fn_01674},
  {"match", fn_01681},
  {"rep", fn_01676},
  {"reverse", fn_01673},
  {"sub", fn_01672},
  {"upper", fn_01675},
  {NULL, NULL}
};

// INLINED
static __forceinline void createmetatable(lua_State* L) {
  fn_01154(L, 0, 1);
  fn_01180(L, &empty_string, 0);
  lua_pushvalue(L, -2);
  lua_setmetatable(L, -2);
  lua_settop(L, -2);
  lua_pushvalue(L, -2);
  fn_01195(L, -2, "__index");
  lua_settop(L, -2);
}

// OFFSET: 0x00438F6F
// FUNCTION: fn_01694
int luaopen_string(lua_State* L) {
  fn_01248(L, "string", strlib);
  fn_01159(L, -1, "gmatch");
  fn_01195(L, -2, "gfind");
  createmetatable(L);
  return 1;
}
