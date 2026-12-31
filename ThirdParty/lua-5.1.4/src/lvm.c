#include <stddef.h>
#include "lua.h"
#include "lobject.h"
#include "lstate.h"
#include "lvm.h"

// OFFSET: 0x0043543E
// FUNCTION: fn_01553
const TValue* luaV_tonumber(const TValue* obj, TValue* n) {
  lua_Number num;
  if (ttisnumber(obj)) {
    return obj;
  }
  if (ttisstring(obj) && luaO_str2d(svalue(obj), &num)) {
    setnvalue(n, num);
    return n;
  } else {
    return NULL;
  }
}
