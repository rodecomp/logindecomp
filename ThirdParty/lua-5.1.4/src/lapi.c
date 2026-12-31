#include "lua.h"
#include "lapi.h"
#include "lobject.h"
#include "lstate.h"

#define api_incr_top(L) \
  { L->top++; }

#define api_checkvalidindex(L, i) api_check(L, (i) != luaO_nilobject)

// OFFSET: 0x004214DC
// FUNCTION: fn_01148
static TValue* index2adr(lua_State* L, int idx) {
  if (idx > 0) {
    TValue* o = L->base + (idx - 1);
    api_check(L, idx <= L->ci->top - L->base);
    if (o >= L->top) {
      return cast(TValue*, luaO_nilobject);
    } else {
      return o;
    }
  } else if (idx > LUA_REGISTRYINDEX) {
    api_check(L, idx != 0 && -idx <= L->top - L->base);
    return L->top + idx;
  } else {
    switch (idx) {
      case LUA_REGISTRYINDEX:
        return registry(L);
      case LUA_ENVIRONINDEX: {
        Closure* func = curr_func(L);
        sethvalue(L, &L->env, func->c.env);
        return &L->env;
      }
      case LUA_GLOBALSINDEX:
        return gt(L);
      default: {
        Closure* func = curr_func(L);
        idx = LUA_GLOBALSINDEX - idx;
        return (idx <= func->c.nupvalues) ? &func->c.upvalue[idx - 1] : cast(TValue*, luaO_nilobject);
      }
    }
  }
}

// OFFSET: 0x00421583
// FUNCTION: fn_01149
void luaA_pushobject(lua_State* L, const TValue* o) {
  setobj2s(L, L->top, o);
  api_incr_top(L);
}

// OFFSET: 0x004215A7
// FUNCTION: fn_01150
LUA_API lua_CFunction lua_atpanic(lua_State* L, lua_CFunction panicf) {
  lua_CFunction old;
  lua_lock(L);
  old = G(L)->panic;
  G(L)->panic = panicf;
  lua_unlock(L);
  return old;
}

// OFFSET: 0x00421921
// FUNCTION: fn_01162
LUA_API int lua_gettop(lua_State* L) {
  return cast_int(L->top - L->base);
}

// OFFSET: 0x0042197C
// FUNCTION: fn_01164
LUA_API void lua_insert(lua_State* L, int idx) {
  StkId p;
  StkId q;
  lua_lock(L);
  p = index2adr(L, idx);
  api_checkvalidindex(L, p);
  for (q = L->top; q > p; q--) {
    setobjs2s(L, q, q - 1);
  }
  setobjs2s(L, p, L->top);
  lua_unlock(L);
}

// OFFSET: 0x004219C7
// FUNCTION: fn_01165
LUA_API int lua_iscfunction(lua_State* L, int idx) {
  StkId o = index2adr(L, idx);
  return iscfunction(o);
}

// OFFSET: 0x00421803
// FUNCTION: fn_01158
LUA_API void lua_getfenv(lua_State* L, int idx) {
  StkId o;
  lua_lock(L);
  o = index2adr(L, idx);
  api_checkvalidindex(L, o);
  switch (ttype(o)) {
    case LUA_TFUNCTION:
      sethvalue(L, L->top, clvalue(o)->c.env);
      break;
    case LUA_TUSERDATA:
      sethvalue(L, L->top, uvalue(o)->env);
      break;
    case LUA_TTHREAD:
      setobj2s(L, L->top, gt(thvalue(o)));
      break;
    default:
      setnilvalue(L->top);
      break;
  }
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x004218AB
// FUNCTION: fn_01160
LUA_API int lua_getmetatable(lua_State* L, int objindex) {
  const TValue* obj;
  Table* mt = NULL;
  int res;
  lua_lock(L);
  obj = index2adr(L, objindex);
  switch (ttype(obj)) {
    case LUA_TTABLE:
      mt = hvalue(obj)->metatable;
      break;
    case LUA_TUSERDATA:
      mt = uvalue(obj)->metatable;
      break;
    default:
      mt = G(L)->mt[ttype(obj)];
      break;
  }
  if (mt == NULL) {
    res = 0;
  } else {
    sethvalue(L, L->top, mt);
    api_incr_top(L);
    res = 1;
  }
  lua_unlock(L);
  return res;
}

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
