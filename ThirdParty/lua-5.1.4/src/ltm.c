#include "lua.h"
#include "lobject.h"
#include "ltm.h"

// GLOBAL: gl_00120
const char* const luaT_typenames[] = {
  "nil", "boolean", "userdata", "number",
  "string", "table", "function", "userdata", "thread",
  "proto", "upval"
};
