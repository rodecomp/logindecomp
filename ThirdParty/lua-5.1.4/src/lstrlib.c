#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include "lua.h"
#include "lauxlib.h"

// GLOBAL: gl_00179
static char empty_string;

// GLOBAL: gl_00196
static char str_sub_empty_string;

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
extern void fn_01176(lua_State* L, lua_CFunction fn, int n);
extern void fn_01151(lua_State* L, int nargs, int nresults);
extern void fn_01161(lua_State* L, int idx);
extern lua_Integer fn_01227(lua_State* L, int narg);
extern int fn_01223(lua_State* L, int narg, const char* extramsg);
extern void fn_01247(luaL_Buffer* B);
extern void fn_01232(lua_State* L, int narg, int t);
extern lua_Integer fn_01243(lua_State* L, int narg, lua_Integer def);
extern lua_Number fn_01229(lua_State* L, int narg);
extern void fn_01222(luaL_Buffer* B);
extern const char* fn_01705(MatchState* ms, const char* s, const char* p, int what);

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

// OFFSET: 0x004380FF
// FUNCTION: fn_01671
static int str_len(lua_State* L) {
  size_t l;
  fn_01228(L, 1, &l);
  lua_pushinteger(L, l);
  return 1;
}

// OFFSET: 0x00438124
// FUNCTION: fn_01672
static int str_sub(lua_State* L) {
  size_t l;
  const char* s = fn_01228(L, 1, &l);
  ptrdiff_t start = posrelat(fn_01227(L, 2), l);
  ptrdiff_t end = posrelat(fn_01243(L, 3, -1), l);
  if (start < 1) start = 1;
  if (end > (ptrdiff_t)l) end = l;
  if (start <= end) {
    fn_01180(L, s + start - 1, end - start + 1);
  } else {
    fn_01180(L, &str_sub_empty_string, 0);
  }
  return 1;
}

// OFFSET: 0x004381AA
// FUNCTION: fn_01673
static int str_reverse(lua_State* L) {
  size_t l;
  luaL_Buffer b;
  const char* s = fn_01228(L, 1, &l);
  luaL_buffinit(L, &b);
  while (l--) {
    luaL_addchar(&b, s[l]);
  }
  fn_01247(&b);
  return 1;
}

// OFFSET: 0x0043825B
// FUNCTION: fn_01674
static int str_lower(lua_State* L) {
  size_t l, i;
  luaL_Buffer b;
  const char* s = fn_01228(L, 1, &l);
  luaL_buffinit(L, &b);
  for (i = 0; i < l; i++) {
    luaL_addchar(&b, tolower(uchar(s[i])));
  }
  fn_01247(&b);
  return 1;
}

// OFFSET: 0x004382FF
// FUNCTION: fn_01675
static int str_upper(lua_State* L) {
  size_t l, i;
  luaL_Buffer b;
  const char* s = fn_01228(L, 1, &l);
  luaL_buffinit(L, &b);
  for (i = 0; i < l; i++) {
    luaL_addchar(&b, toupper(uchar(s[i])));
  }
  fn_01247(&b);
  return 1;
}

// OFFSET: 0x004383A3
// FUNCTION: fn_01676
static int str_rep(lua_State* L) {
  size_t l;
  const char* s = fn_01228(L, 1, &l);
  int n = fn_01227(L, 2);
  luaL_Buffer b;
  luaL_buffinit(L, &b);
  while (n-- > 0) {
    fn_01220(&b, s, l);
  }
  fn_01247(&b);
  return 1;
}

// OFFSET: 0x00438423
// FUNCTION: fn_01677
static int str_byte(lua_State* L) {
  size_t l;
  const char* s = fn_01228(L, 1, &l);
  ptrdiff_t start = posrelat(fn_01243(L, 2, 1), l);
  ptrdiff_t end = posrelat(fn_01243(L, 3, start), l);
  int n, i;
  if (start <= 0) start = 1;
  if ((size_t)end > l) end = l;
  if (start > end) return 0;
  n = end - start + 1;
  if (start + n <= end) {
    fn_01234(L, "string slice too long");
  }
  fn_01231(L, n, "string slice too long");
  for (i = 0; i < n; i++) {
    lua_pushinteger(L, uchar(s[start + i - 1]));
  }
  return n;
}

// OFFSET: 0x004384D5
// FUNCTION: fn_01678
static int str_char(lua_State* L) {
  int n = lua_gettop(L);
  int i;
  luaL_Buffer b;
  luaL_buffinit(L, &b);
  for (i = 1; i <= n; i++) {
    int c = fn_01227(L, i);
    if (uchar(c) != c) {
      fn_01223(L, i, "invalid value");
    }
    luaL_addchar(&b, c);
  }
  fn_01247(&b);
  return 1;
}

// OFFSET: 0x00439886
// FUNCTION: fn_01707
static int writer(lua_State* L, const void* p, size_t size, void* ud) {
  fn_01220((luaL_Buffer*)ud, (const char*)p, size);
  return 0;
}

// OFFSET: 0x00438584
// FUNCTION: fn_01679
static int str_dump(lua_State* L) {
  luaL_Buffer b;
  fn_01232(L, 1, LUA_TFUNCTION);
  lua_settop(L, 1);
  luaL_buffinit(L, &b);
  if (lua_dump(L, writer, &b) != 0) {
    fn_01234(L, "unable to dump given function");
  }
  fn_01247(&b);
  return 1;
}

// OFFSET: 0x004396C4
// FUNCTION: fn_01706
static int str_find_aux(lua_State* L, int find) {
  size_t l1, l2;
  const char* s = fn_01228(L, 1, &l1);
  const char* p = fn_01228(L, 2, &l2);
  ptrdiff_t init = posrelat(fn_01243(L, 3, 1), l1) - 1;
  if (init < 0) init = 0;
  else if ((size_t)init > l1) init = l1;
  if (find && (lua_toboolean(L, 4) || !strpbrk(p, "^$*+?.([%-"))) {
    const char* s2 = lmemfind(s + init, l1 - init, p, l2);
    if (s2) {
      lua_pushinteger(L, s2 - s + 1);
      lua_pushinteger(L, s2 - s + l2);
      return 2;
    }
  } else {
    MatchState ms;
    int anchor = *p == '^';
    const char* s1;
    if (anchor) p++;
    s1 = s + init;
    ms.L = L;
    ms.src_init = s;
    ms.src_end = s + l1;
    do {
      const char* res;
      ms.level = 0;
      if ((res = match(&ms, s1, p)) != NULL) {
        if (find) {
          lua_pushinteger(L, s1 - s + 1);
          lua_pushinteger(L, res - s);
          return push_captures(&ms, NULL, NULL) + 2;
        }
        return push_captures(&ms, s1, res);
      }
    } while (s1++ < ms.src_end && !anchor);
  }
  lua_pushnil(L);
  return 1;
}

// OFFSET: 0x004385FD
// FUNCTION: fn_01680
static int str_find(lua_State* L) {
  return str_find_aux(L, 1);
}

// OFFSET: 0x0043860E
// FUNCTION: fn_01681
static int str_match(lua_State* L) {
  return str_find_aux(L, 0);
}

// OFFSET: 0x0043861F
// FUNCTION: fn_01682
static int gmatch(lua_State* L) {
  fn_01228(L, 1, NULL);
  fn_01228(L, 2, NULL);
  lua_settop(L, 2);
  lua_pushinteger(L, 0);
  fn_01176(L, gmatch_aux, 3);
  return 1;
}

// OFFSET: 0x00438660
// FUNCTION: fn_01683
static int gfind_nodef(lua_State* L) {
  return fn_01234(L, "'string.gfind' was renamed to 'string.gmatch'");
}

// OFFSET: 0x00438AAB
// FUNCTION: fn_01686
static void add_s(MatchState* ms, luaL_Buffer* b, const char* s, const char* e) {
  size_t l, i;
  const char* news = fn_01205(ms->L, 3, &l);
  for (i = 0; i < l; i++) {
    if (news[i] != L_ESC) {
      luaL_addchar(b, news[i]);
    } else {
      i++;
      if (!isdigit(uchar(news[i]))) {
        luaL_addchar(b, news[i]);
      } else if (news[i] == '0') {
        fn_01220(b, s, e - s);
      } else {
        push_onecapture(ms, news[i] - '1', s, e);
        fn_01222(b);
      }
    }
  }
}

// OFFSET: 0x00438B71
// FUNCTION: fn_01687
static void add_value(MatchState* ms, luaL_Buffer* b, const char* s, const char* e) {
  lua_State* L = ms->L;
  switch (lua_type(L, 3)) {
    case LUA_TNUMBER:
    case LUA_TSTRING:
      add_s(ms, b, s, e);
      return;
    case LUA_TFUNCTION: {
      int n;
      lua_pushvalue(L, 3);
      n = push_captures(ms, s, e);
      fn_01151(L, n, 1);
      break;
    }
    case LUA_TTABLE:
      push_onecapture(ms, 0, s, e);
      fn_01161(L, 3);
      break;
  }
  if (!lua_toboolean(L, -1)) {
    lua_settop(L, -2);
    fn_01180(L, s, e - s);
  } else if (!lua_isstring(L, -1)) {
    fn_01234(L, "invalid replacement value (a %s)", lua_typename(L, lua_type(L, -1)));
  }
  fn_01222(b);
}

// OFFSET: 0x00438674
// FUNCTION: fn_01684
static int str_gsub(lua_State* L) {
  size_t srcl;
  const char* src = fn_01228(L, 1, &srcl);
  const char* p = fn_01228(L, 2, NULL);
  int tr = lua_type(L, 3);
  int max_s = fn_01243(L, 4, srcl + 1);
  int anchor = *p == '^';
  int n;
  MatchState ms;
  luaL_Buffer b;
  if (anchor) p++;
  n = 0;
  if (tr != LUA_TNUMBER && tr != LUA_TSTRING && tr != LUA_TFUNCTION && tr != LUA_TTABLE) {
    fn_01223(L, 3, "string/function/table expected");
  }
  luaL_buffinit(L, &b);
  ms.L = L;
  ms.src_init = src;
  ms.src_end = src + srcl;
  while (n < max_s) {
    const char* e;
    ms.level = 0;
    e = match(&ms, src, p);
    if (e) {
      n++;
      add_value(&ms, &b, src, e);
    }
    if (e && e > src) {
      src = e;
    } else if (src < ms.src_end) {
      luaL_addchar(&b, *src++);
    } else {
      break;
    }
    if (anchor) break;
  }
  fn_01220(&b, src, ms.src_end - src);
  fn_01247(&b);
  lua_pushinteger(L, n);
  return 2;
}

// OFFSET: 0x0043882B
// FUNCTION: fn_01685
static int str_format(lua_State* L) {
  int top = lua_gettop(L);
  int arg = 1;
  size_t sfl;
  const char* strfrmt = fn_01228(L, arg, &sfl);
  const char* strfrmt_end = strfrmt + sfl;
  luaL_Buffer b;
  luaL_buffinit(L, &b);
  while (strfrmt < strfrmt_end) {
    if (*strfrmt != L_ESC) {
      luaL_addchar(&b, *strfrmt++);
    } else if (*++strfrmt == L_ESC) {
      luaL_addchar(&b, *strfrmt++);
    } else {
      char form[sizeof(FLAGS) + sizeof(LUA_INTFRMLEN) + 10];
      char buff[512];
      if (++arg > top) {
        fn_01223(L, arg, "no value");
      }
      strfrmt = scanformat(L, strfrmt, form);
      switch (*strfrmt++) {
        case 'c':
          sprintf(buff, form, (int)fn_01229(L, arg));
          break;
        case 'd': case 'i':
          addintlen(form);
          sprintf(buff, form, (long)fn_01229(L, arg));
          break;
        case 'o': case 'u': case 'x': case 'X':
          addintlen(form);
          sprintf(buff, form, (unsigned long)fn_01229(L, arg));
          break;
        case 'e': case 'E': case 'f': case 'g': case 'G':
          sprintf(buff, form, fn_01229(L, arg));
          break;
        case 'q':
          addquoted(L, &b, arg);
          continue;
        case 's': {
          size_t l;
          const char* s = fn_01228(L, arg, &l);
          if (!strchr(form, '.') && l >= 100) {
            lua_pushvalue(L, arg);
            fn_01222(&b);
            continue;
          }
          sprintf(buff, form, s);
          break;
        }
        default:
          return fn_01234(L, "invalid option '%%%c' to 'format'", strfrmt[-1]);
      }
      fn_01220(&b, buff, strlen(buff));
    }
  }
  fn_01247(&b);
  return 1;
}

// OFFSET: 0x00439679
// FUNCTION: fn_01705
const char* fn_01705(MatchState* ms, const char* s, const char* p, int what) {
  const char* res;
  int level = ms->level;
  if (level >= LUA_MAXCAPTURES) {
    fn_01234(ms->L, "too many captures");
  }
  ms->capture[level].init = s;
  ms->capture[level].len = what;
  ms->level = level + 1;
  if ((res = match(ms, s, p)) == NULL) {
    ms->level--;
  }
  return res;
}

// GLOBAL: gl_00170
static const luaL_Reg strlib[] = {
  {"byte", str_byte},
  {"char", str_char},
  {"dump", str_dump},
  {"find", str_find},
  {"format", str_format},
  {"gfind", gfind_nodef},
  {"gmatch", gmatch},
  {"gsub", str_gsub},
  {"len", str_len},
  {"lower", str_lower},
  {"match", str_match},
  {"rep", str_rep},
  {"reverse", str_reverse},
  {"sub", str_sub},
  {"upper", str_upper},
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
