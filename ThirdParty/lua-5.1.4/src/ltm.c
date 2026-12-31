#include "lua.h"
#include "lobject.h"
#include "ltm.h"
#include "lstate.h"
#include "ltable.h"

// GLOBAL: gl_00120
const char* const luaT_typenames[] = {
  "nil", "boolean", "userdata", "number",
  "string", "table", "function", "userdata", "thread",
  "proto", "upval"
};

// OFFSET: 0x0043557D
// FUNCTION: fn_01556
const TValue* luaT_gettm(Table* events, TMS event, TString* ename) {
  const TValue* tm = luaH_getstr(events, ename);
  lua_assert(event <= TM_EQ);
  if (ttisnil(tm)) {
    events->flags |= cast_byte(1u << event);
    return NULL;
  } else {
    return tm;
  }
}

// OFFSET: 0x004355A7
// FUNCTION: fn_01557
const TValue* luaT_gettmbyobj(lua_State* L, const TValue* o, TMS event) {
  Table* mt;
  switch (ttype(o)) {
    case LUA_TTABLE:
      mt = hvalue(o)->metatable;
      break;
    case LUA_TUSERDATA:
      mt = uvalue(o)->metatable;
      break;
    default:
      mt = G(L)->mt[ttype(o)];
  }
  return (mt ? luaH_getstr(mt, G(L)->tmname[event]) : luaO_nilobject);
}
