#pragma once

#include <stddef.h>
#include <stdio.h>
#include "lua.h"

#ifndef LUALIB_API
#define LUALIB_API LUA_API
#endif

#ifndef LUAL_BUFFERSIZE
#define LUAL_BUFFERSIZE BUFSIZ
#endif

typedef struct luaL_Reg {
  /* 0000 */ const char* name;
  /* 0004 */ lua_CFunction func;
} luaL_Reg;

typedef struct luaL_Buffer {
  /* 0000 */ char* p;
  /* 0004 */ int lvl;
  /* 0008 */ lua_State* L;
  /* 000C */ char buffer[LUAL_BUFFERSIZE];
} luaL_Buffer;

LUALIB_API void luaL_buffinit(lua_State* L, luaL_Buffer* B);
