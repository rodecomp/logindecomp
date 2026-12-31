#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "lua.h"
#include "lauxlib.h"

extern void fn_01154(lua_State* L, int narr, int nrec);
extern void fn_01159(lua_State* L, int idx, const char* k);
extern const char* fn_01177(lua_State* L, const char* fmt, ...);
extern void fn_01183(lua_State* L, const char* s);
extern void fn_01195(lua_State* L, int idx, const char* k);
extern lua_Integer fn_01204(lua_State* L, int idx);
extern void fn_01220(luaL_Buffer* B, const char* s, size_t l);
extern const char* fn_01228(lua_State* L, int narg, size_t* len);
extern lua_Number fn_01229(lua_State* L, int narg);
extern int fn_01230(lua_State* L, int narg, const char* def, const char* const lst[]);
extern void fn_01232(lua_State* L, int narg, int t);
extern int fn_01234(lua_State* L, const char* fmt, ...);
extern lua_Integer fn_01243(lua_State* L, int narg, lua_Integer def);
extern const char* fn_01244(lua_State* L, int narg, const char* def, size_t* len);
extern lua_Number fn_01245(lua_State* L, int narg, lua_Number def);
extern char* fn_01246(luaL_Buffer* B);
extern void fn_01247(luaL_Buffer* B);
extern void fn_01248(lua_State* L, const char* libname, const luaL_Reg* l);

#define luaL_addchar(B, c) \
  ((void)((B)->p < ((B)->buffer + LUAL_BUFFERSIZE) || fn_01246(B)), (*(B)->p++ = (char)(c)))

// OFFSET: 0x0043808C
// FUNCTION: fn_01669
static int os_pushresult(lua_State* L, int ok, const char* filename) {
  int en = errno;
  if (ok) {
    lua_pushboolean(L, 1);
    return 1;
  } else {
    lua_pushnil(L);
    fn_01177(L, "%s: %s", filename, strerror(en));
    lua_pushinteger(L, en);
    return 3;
  }
}

// OFFSET: 0x00437AFF
// FUNCTION: fn_01656
static int os_execute(lua_State* L) {
  lua_pushinteger(L, system(fn_01244(L, 1, NULL, NULL)));
  return 1;
}

// OFFSET: 0x00437B27
// FUNCTION: fn_01657
static int os_remove(lua_State* L) {
  const char* filename = fn_01228(L, 1, NULL);
  return os_pushresult(L, remove(filename) == 0, filename);
}

// OFFSET: 0x00437B54
// FUNCTION: fn_01658
static int os_rename(lua_State* L) {
  const char* from = fn_01228(L, 1, NULL);
  const char* to = fn_01228(L, 2, NULL);
  return os_pushresult(L, rename(from, to) == 0, from);
}

// OFFSET: 0x00437B93
// FUNCTION: fn_01659
static int os_tmpname(lua_State* L) {
  char buff[L_tmpnam];
  if (tmpnam(buff) == NULL) {
    return fn_01234(L, "unable to generate a unique filename");
  }
  fn_01183(L, buff);
  return 1;
}

// OFFSET: 0x00437BE7
// FUNCTION: fn_01660
static int os_getenv(lua_State* L) {
  fn_01183(L, getenv(fn_01228(L, 1, NULL)));
  return 1;
}

// OFFSET: 0x00437C0D
// FUNCTION: fn_01661
int os_clock(lua_State* L) {
  lua_pushnumber(L, ((lua_Number)clock()) / (lua_Number)CLOCKS_PER_SEC);
  return 1;
}

// OFFSET: 0x004380DF
// FUNCTION: fn_01670
static void setfield(lua_State* L, const char* key, int value) {
  lua_pushinteger(L, value);
  fn_01195(L, -2, key);
}

// INLINED
static __forceinline void setboolfield(lua_State* L, const char* key, int value) {
  if (value >= 0) {
    lua_pushboolean(L, value);
    fn_01195(L, -2, key);
  }
}

// INLINED
static __forceinline int getboolfield(lua_State* L, const char* key) {
  int res;
  fn_01159(L, -1, key);
  res = lua_type(L, -1) == LUA_TNIL ? -1 : lua_toboolean(L, -1);
  lua_settop(L, -2);
  return res;
}

// OFFSET: 0x00438017
// FUNCTION: fn_01667
static int getfield(lua_State* L, const char* key, int def) {
  int res;
  fn_01159(L, -1, key);
  if (lua_isnumber(L, -1)) {
    res = (int)fn_01204(L, -1);
  } else if (def < 0) {
    return fn_01234(L, "field '%s' missing in date table", key);
  } else {
    res = def;
  }
  lua_settop(L, -2);
  return res;
}

// OFFSET: 0x00437C3C
// FUNCTION: fn_01662
static int os_date(lua_State* L) {
  const char* format = fn_01244(L, 1, "%c", NULL);
  time_t t = lua_type(L, 2) <= LUA_TNIL ? time(NULL) : (time_t)fn_01229(L, 2);
  struct tm* stm;
  if (*format == '!') {
    stm = gmtime(&t);
    format++;
  } else {
    stm = localtime(&t);
  }

  if (stm == NULL) {
    lua_pushnil(L);
  } else if (strcmp(format, "*t") == 0) {
    fn_01154(L, 0, 9);
    setfield(L, "sec", stm->tm_sec);
    setfield(L, "min", stm->tm_min);
    setfield(L, "hour", stm->tm_hour);
    setfield(L, "day", stm->tm_mday);
    setfield(L, "month", stm->tm_mon + 1);
    setfield(L, "year", stm->tm_year + 1900);
    setfield(L, "wday", stm->tm_wday + 1);
    setfield(L, "yday", stm->tm_yday + 1);
    setboolfield(L, "isdst", stm->tm_isdst);
  } else {
    char cc[3];
    luaL_Buffer b;
    cc[0] = '%';
    cc[2] = '\0';
    luaL_buffinit(L, &b);
    for (; *format; format++) {
      if (*format == '%' && *(format + 1) != '\0') {
        char buff[200];
        size_t len;
        cc[1] = *(++format);
        len = strftime(buff, sizeof(buff), cc, stm);
        fn_01220(&b, buff, len);
      } else {
        luaL_addchar(&b, *format);
      }
    }
    fn_01247(&b);
  }
  return 1;
}

// OFFSET: 0x00437E41
// FUNCTION: fn_01663
static int os_time(lua_State* L) {
  time_t t;
  if (lua_type(L, 1) <= LUA_TNIL) {
    t = time(NULL);
  } else {
    struct tm ts;
    fn_01232(L, 1, LUA_TTABLE);
    lua_settop(L, 1);
    ts.tm_sec = getfield(L, "sec", 0);
    ts.tm_min = getfield(L, "min", 0);
    ts.tm_hour = getfield(L, "hour", 12);
    ts.tm_mday = getfield(L, "day", -1);
    ts.tm_mon = getfield(L, "month", -1) - 1;
    ts.tm_year = getfield(L, "year", -1) - 1900;
    ts.tm_isdst = getboolfield(L, "isdst");
    t = mktime(&ts);
  }

  if (t == (time_t)-1) {
    lua_pushnil(L);
  } else {
    lua_pushnumber(L, (lua_Number)t);
  }
  return 1;
}

// OFFSET: 0x00437F65
// FUNCTION: fn_01664
static int os_difftime(lua_State* L) {
  lua_pushnumber(L, difftime((time_t)fn_01229(L, 1), (time_t)fn_01245(L, 2, 0)));
  return 1;
}

// OFFSET: 0x00437FB7
// FUNCTION: fn_01665
static int os_setlocale(lua_State* L) {
  // GLOBAL: gl_00191
  static const int cat[] = {LC_ALL, LC_COLLATE, LC_CTYPE, LC_MONETARY, LC_NUMERIC, LC_TIME};
  // GLOBAL: gl_00192
  static const char* const catnames[] = {"all", "collate", "ctype", "monetary", "numeric", "time", NULL};
  const char* locale = fn_01244(L, 1, NULL, NULL);
  int op = fn_01230(L, 2, "all", catnames);
  fn_01183(L, setlocale(cat[op], locale));
  return 1;
}

// OFFSET: 0x00437FFE
// FUNCTION: fn_01666
static int os_exit(lua_State* L) {
  exit((int)fn_01243(L, 1, EXIT_SUCCESS));
}

// GLOBAL: gl_00193
static const luaL_Reg syslib[] = {
  {"clock", os_clock},
  {"date", os_date},
  {"difftime", os_difftime},
  {"execute", os_execute},
  {"exit", os_exit},
  {"getenv", os_getenv},
  {"remove", os_remove},
  {"rename", os_rename},
  {"setlocale", os_setlocale},
  {"time", os_time},
  {"tmpname", os_tmpname},
  {NULL, NULL}
};

// OFFSET: 0x0043806F
// FUNCTION: fn_01668
int luaopen_os(lua_State* L) {
  fn_01248(L, "os", syslib);
  return 1;
}
