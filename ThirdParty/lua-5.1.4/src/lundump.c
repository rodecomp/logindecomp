#include <string.h>
#include "lua.h"
#include "llimits.h"
#include "lundump.h"

// OFFSET: 0x0044039B
// FUNCTION: fn_01944
void luaU_header(char* h) {
  int x = 1;
  memcpy(h, LUA_SIGNATURE, sizeof(LUA_SIGNATURE) - 1);
  h += sizeof(LUA_SIGNATURE) - 1;
  *h++ = LUAC_VERSION;
  *h++ = LUAC_FORMAT;
  *h++ = *(char*)&x;
  *h++ = sizeof(int);
  *h++ = sizeof(size_t);
  *h++ = sizeof(Instruction);
  *h++ = sizeof(lua_Number);
  *h++ = ((lua_Number)0.5 == 0);
}
