#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include "lua.h"
#include "ldebug.h"
#include "lobject.h"
#include "lopcodes.h"
#include "lstate.h"

// OFFSET: 0x004307E1
// FUNCTION: fn_01441
LUA_API int lua_sethook(lua_State* L, lua_Hook func, int mask, int count) {
  if (func == NULL || mask == 0) {
    mask = 0;
    func = NULL;
  }
  L->hook = func;
  L->basehookcount = count;
  resethookcount(L);
  L->hookmask = cast_byte(mask);
  return 1;
}

// OFFSET: 0x00430674
// FUNCTION: fn_01435
LUA_API lua_Hook lua_gethook(lua_State* L) {
  return L->hook;
}

// OFFSET: 0x0043068A
// FUNCTION: fn_01437
LUA_API int lua_gethookmask(lua_State* L) {
  return L->hookmask;
}

// OFFSET: 0x0043067F
// FUNCTION: fn_01436
LUA_API int lua_gethookcount(lua_State* L) {
  return L->basehookcount;
}

// OFFSET: 0x00430781
// FUNCTION: fn_01440
LUA_API int lua_getstack(lua_State* L, int level, lua_Debug* ar) {
  int status;
  CallInfo* ci;
  lua_lock(L);
  for (ci = L->ci; level > 0 && ci > L->base_ci; ci--) {
    level--;
    if (f_isLua(ci)) {
      level -= ci->tailcalls;
    }
  }
  if (level == 0 && ci > L->base_ci) {
    status = 1;
    ar->i_ci = cast_int(ci - L->base_ci);
  } else if (level < 0) {
    status = 1;
    ar->i_ci = 0;
  } else {
    status = 0;
  }
  lua_unlock(L);
  return status;
}

#define check(x) if (!(x)) return 0;

// OFFSET: 0x00430441
// FUNCTION: fn_01429
int luaG_checkopenop(Instruction i) {
  switch (GET_OPCODE(i)) {
    case OP_CALL:
    case OP_TAILCALL:
    case OP_RETURN:
    case OP_SETLIST: {
      check(GETARG_B(i) == 0);
      return 1;
    }
    default:
      return 0;
  }
}

#undef check
