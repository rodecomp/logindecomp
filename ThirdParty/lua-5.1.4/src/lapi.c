#include "lua.h"
#include "lobject.h"
#include "lstate.h"

#define api_incr_top(L) \
  { L->top++; }

// OFFSET: 0x00421C25
// FUNCTION: fn_01175
LUA_API void lua_pushboolean(lua_State* L, int b) {
  lua_lock(L);
  setbvalue(L->top, (b != 0));
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421CFF
// FUNCTION: fn_01178
LUA_API void lua_pushinteger(lua_State* L, lua_Integer n) {
  lua_lock(L);
  setnvalue(L->top, cast_num(n));
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421D22
// FUNCTION: fn_01179
LUA_API void lua_pushlightuserdata(lua_State* L, void* p) {
  lua_lock(L);
  setpvalue(L->top, p);
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421D7A
// FUNCTION: fn_01181
LUA_API void lua_pushnil(lua_State* L) {
  lua_lock(L);
  setnilvalue(L->top);
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421D8D
// FUNCTION: fn_01182
LUA_API void lua_pushnumber(lua_State* L, lua_Number n) {
  lua_lock(L);
  setnvalue(L->top, n);
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421DDE
// FUNCTION: fn_01184
LUA_API int lua_pushthread(lua_State* L) {
  lua_lock(L);
  setthvalue(L, L->top, L);
  api_incr_top(L);
  lua_unlock(L);
  return (G(L)->mainthread == L);
}

// OFFSET: 0x00422196
// FUNCTION: fn_01196
LUA_API void lua_setlevel(lua_State* from, lua_State* to) {
  to->nCcalls = from->nCcalls;
}

// OFFSET: 0x00422262
// FUNCTION: fn_01199
LUA_API void lua_settop(lua_State* L, int idx) {
  lua_lock(L);
  if (idx >= 0) {
    while (L->top < L->base + idx) {
      setnilvalue(L->top++);
    }
    L->top = L->base + idx;
  } else {
    L->top += idx + 1;
  }
  lua_unlock(L);
}

// OFFSET: 0x0042231B
// FUNCTION: fn_01201
LUA_API int lua_status(lua_State* L) {
  return L->status;
}

// OFFSET: 0x00422513
// FUNCTION: fn_01212
LUA_API void lua_xmove(lua_State* from, lua_State* to, int n) {
  int i;
  if (from == to) {
    return;
  }
  lua_lock(to);
  from->top -= n;
  for (i = 0; i < n; i++) {
    setobj2s(to, to->top++, from->top + i);
  }
  lua_unlock(to);
}
