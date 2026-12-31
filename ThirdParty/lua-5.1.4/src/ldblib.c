#include <string.h>
#include "lua.h"

// OFFSET: 0x0043AA14
// FUNCTION: fn_01756
int makemask(const char* smask, int count) {
  int mask = 0;
  if (strchr(smask, 'c')) {
    mask |= LUA_MASKCALL;
  }
  if (strchr(smask, 'r')) {
    mask |= LUA_MASKRET;
  }
  if (strchr(smask, 'l')) {
    mask |= LUA_MASKLINE;
  }
  if (count > 0) {
    mask |= LUA_MASKCOUNT;
  }
  return mask;
}

// OFFSET: 0x00439F57
// FUNCTION: fn_01737
int db_getregistry(lua_State* L) {
  lua_pushvalue(L, LUA_REGISTRYINDEX);
  return 1;
}

// OFFSET: 0x0043A947
// FUNCTION: fn_01753
lua_State* getthread(lua_State* L, int* arg) {
  if (lua_type(L, 1) == LUA_TTHREAD) {
    *arg = 1;
    return lua_tothread(L, 1);
  } else {
    *arg = 0;
    return L;
  }
}
