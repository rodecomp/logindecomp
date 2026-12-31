#pragma once

#include <stddef.h>
#include <stdio.h>

typedef struct lua_State lua_State;
typedef int (*lua_CFunction)(lua_State* L);
typedef double lua_Number;
typedef ptrdiff_t lua_Integer;

#define LUA_REGISTRYINDEX (-10000)
#define LUA_TNONE (-1)
#define LUA_TNUMBER 3
#define LUA_TSTRING 4
#define LUA_MINSTACK 20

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

#ifdef __cplusplus
extern "C" {
#endif
int lua_gettop(lua_State* L);
int lua_isnumber(lua_State* L, int idx);
void lua_pushvalue(lua_State* L, int idx);
void lua_remove(lua_State* L, int idx);
lua_Number lua_tonumber(lua_State* L, int idx);
int lua_type(lua_State* L, int idx);
#ifdef __cplusplus
}
#endif
