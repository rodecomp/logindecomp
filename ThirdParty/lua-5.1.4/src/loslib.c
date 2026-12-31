#include <time.h>
#include "lua.h"

// OFFSET: 0x00437C0D
// FUNCTION: fn_01661
int os_clock(lua_State* L) {
  lua_pushnumber(L, ((lua_Number)clock()) / (lua_Number)CLOCKS_PER_SEC);
  return 1;
}
