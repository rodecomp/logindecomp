#include <stddef.h>
#include "lua.h"
#include "lauxlib.h"

extern int luaopen_base(lua_State* L);
extern int luaopen_package(lua_State* L);
extern int luaopen_table(lua_State* L);
extern int luaopen_io(lua_State* L);
extern int luaopen_os(lua_State* L);
extern int luaopen_string(lua_State* L);
extern int luaopen_math(lua_State* L);
extern int luaopen_debug(lua_State* L);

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
void luaL_openlibs(lua_State* L) {
  const luaL_Reg* lib = lualibs;
  for (; lib->func; lib++) {
    lua_pushcclosure(L, lib->func, 0);
    lua_pushstring(L, lib->name);
    lua_call(L, 1, 0);
  }
}
