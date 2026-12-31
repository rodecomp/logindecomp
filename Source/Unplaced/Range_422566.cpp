#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "Range_422566.h"

extern "C" {
void lua_call(lua_State* L, int nargs, int nresults);
void lua_concat(lua_State* L, int n);
size_t lua_objlen(lua_State* L, int idx);
void lua_pushcclosure(lua_State* L, lua_CFunction fn, int n);
const char* lua_pushfstring(lua_State* L, const char* fmt, ...);
void lua_pushlstring(lua_State* L, const char* s, size_t len);
void lua_pushstring(lua_State* L, const char* s);
lua_Integer fn_01204(lua_State* L, int idx);
const char* lua_tolstring(lua_State* L, int idx, size_t* len);
int luaL_argerror(lua_State* L, int narg, const char* extramsg);
int luaL_getmetafield(lua_State* L, int obj, const char* event);
void fn_01252(lua_State* L, int narg, int tag);
int luaopen_base(lua_State* L);
int luaopen_package(lua_State* L);
int luaopen_table(lua_State* L);
int luaopen_io(lua_State* L);
int luaopen_os(lua_State* L);
int luaopen_string(lua_State* L);
int luaopen_math(lua_State* L);
int luaopen_debug(lua_State* L);
}

#define LIMIT (LUA_MINSTACK/2)
#define bufflen(B) ((B)->p - (B)->buffer)
#define abs_index(L, i) ((i) > 0 || (i) <= LUA_REGISTRYINDEX ? (i) : lua_gettop(L) + (i) + 1)

// GLOBAL: gl_00210
static char openlibs_empty_string;

// GLOBAL: gl_00206
static const luaL_Reg lualibs[] = {
  {&openlibs_empty_string, luaopen_base},
  {"package", luaopen_package},
  {"table", luaopen_table},
  {"io", luaopen_io},
  {"os", luaopen_os},
  {"string", luaopen_string},
  {"math", luaopen_math},
  {"debug", luaopen_debug},
  {NULL, NULL}
};

// OFFSET: 0x00422566
// FUNCTION: fn_01213
void fn_01213(lua_State* L) {
  const luaL_Reg* lib = lualibs;
  for (; lib->func; lib++) {
    lua_pushcclosure(L, lib->func, 0);
    lua_pushstring(L, lib->name);
    lua_call(L, 1, 0);
  }
}

// OFFSET: 0x004225A5
// FUNCTION: fn_01214
void fn_01214(luaL_Buffer* B) {
  if (B->lvl > 1) {
    lua_State* L = B->L;
    int toget = 1;
    size_t toplen = lua_objlen(L, -1);
    do {
      size_t l = lua_objlen(L, -(toget + 1));
      if (B->lvl - toget + 1 >= LIMIT || toplen > l) {
        toplen += l;
        toget++;
      } else {
        break;
      }
    } while (toget < B->lvl);
    lua_concat(L, toget);
    B->lvl = B->lvl - toget + 1;
  }
}

// OFFSET: 0x00422608
// FUNCTION: fn_01215
int fn_01215(luaL_Buffer* B) {
  size_t l = bufflen(B);
  if (l == 0) {
    return 0;
  } else {
    lua_pushlstring(B->L, B->buffer, l);
    B->p = B->buffer;
    B->lvl++;
    return 1;
  }
}

// OFFSET: 0x00422635
// FUNCTION: fn_01216
int fn_01216(lua_State* L, const char* what, int fnameindex) {
  const char* serr = strerror(errno);
  const char* filename = lua_tolstring(L, fnameindex, NULL) + 1;
  lua_pushfstring(L, "cannot %s %s: %s", what, filename, serr);
  lua_remove(L, fnameindex);
  return 6;
}

// OFFSET: 0x00422896
// FUNCTION: fn_01225
int fn_01225(lua_State* L, int obj, const char* e) {
  obj = abs_index(L, obj);
  if (!luaL_getmetafield(L, obj, e)) {
    return 0;
  }
  lua_pushvalue(L, obj);
  lua_call(L, 1, 1);
  return 1;
}

// OFFSET: 0x004228E7
// FUNCTION: fn_01226
void fn_01226(lua_State* L, int narg) {
  if (lua_type(L, narg) == LUA_TNONE) {
    luaL_argerror(L, narg, "value expected");
  }
}

// OFFSET: 0x00422911
// FUNCTION: fn_01227
lua_Integer fn_01227(lua_State* L, int narg) {
  lua_Integer d = fn_01204(L, narg);
  if (d == 0 && !lua_isnumber(L, narg)) {
    fn_01252(L, narg, LUA_TNUMBER);
  }
  return d;
}

// OFFSET: 0x0042294E
// FUNCTION: fn_01228
const char* fn_01228(lua_State* L, int narg, size_t* len) {
  const char* s = lua_tolstring(L, narg, len);
  if (!s) {
    fn_01252(L, narg, LUA_TSTRING);
  }
  return s;
}

// OFFSET: 0x0042297E
// FUNCTION: fn_01229
lua_Number fn_01229(lua_State* L, int narg) {
  lua_Number d = lua_tonumber(L, narg);
  if (d == 0 && !lua_isnumber(L, narg)) {
    fn_01252(L, narg, LUA_TNUMBER);
  }
  return d;
}
