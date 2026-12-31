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
LUALIB_API void luaL_register(lua_State* L, const char* libname, const luaL_Reg* l);
LUALIB_API int luaL_getmetafield(lua_State* L, int obj, const char* event);
LUALIB_API int luaL_argerror(lua_State* L, int narg, const char* extramsg);
LUALIB_API const char* luaL_optlstring(lua_State* L, int narg, const char* def, size_t* len);
LUALIB_API lua_Number luaL_optnumber(lua_State* L, int narg, lua_Number def);
LUALIB_API lua_Integer luaL_optinteger(lua_State* L, int narg, lua_Integer def);
LUALIB_API void luaL_checkstack(lua_State* L, int space, const char* mes);
LUALIB_API void luaL_checktype(lua_State* L, int narg, int t);
LUALIB_API int luaL_newmetatable(lua_State* L, const char* tname);
LUALIB_API void* luaL_checkudata(lua_State* L, int ud, const char* tname);
LUALIB_API void luaL_where(lua_State* L, int level);
LUALIB_API int luaL_error(lua_State* L, const char* fmt, ...);
LUALIB_API int luaL_checkoption(lua_State* L, int narg, const char* def, const char* const lst[]);
LUALIB_API int luaL_loadfile(lua_State* L, const char* filename);
LUALIB_API int luaL_loadbuffer(lua_State* L, const char* buff, size_t size, const char* name);
LUALIB_API const char* luaL_gsub(lua_State* L, const char* s, const char* p, const char* r);
LUALIB_API char* luaL_prepbuffer(luaL_Buffer* B);
LUALIB_API void luaL_addlstring(luaL_Buffer* B, const char* s, size_t l);
LUALIB_API void luaL_addvalue(luaL_Buffer* B);
LUALIB_API void luaL_pushresult(luaL_Buffer* B);
