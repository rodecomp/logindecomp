#include "lua.h"

#ifndef LUA_YIELD
#define LUA_YIELD 1
#endif

#define CO_RUN 0
#define CO_SUS 1
#define CO_NOR 2
#define CO_DEAD 3

// OFFSET: 0x004360A7
// FUNCTION: fn_01588
int luaB_corunning(lua_State* L) {
  if (lua_pushthread(L)) {
    lua_pushnil(L);
  }
  return 1;
}

// OFFSET: 0x0043627B
// FUNCTION: fn_01592
int costatus(lua_State* L, lua_State* co) {
  if (L == co) {
    return CO_RUN;
  }
  switch (lua_status(co)) {
    case LUA_YIELD:
      return CO_SUS;
    case 0: {
      lua_Debug ar;
      if (lua_getstack(co, 0, &ar) > 0) {
        return CO_NOR;
      } else if (lua_gettop(co) == 0) {
        return CO_DEAD;
      } else {
        return CO_SUS;
      }
    }
    default:
      return CO_DEAD;
  }
}

// OFFSET: 0x0043645A
// FUNCTION: fn_01596
int load_aux(lua_State* L, int status) {
  if (status == 0) {
    return 1;
  } else {
    lua_pushnil(L);
    lua_insert(L, -2);
    return 2;
  }
}
