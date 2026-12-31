#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include "lua.h"
#include "lauxlib.h"

#define LUA_VERSION "Lua 5.1"

#ifndef LUA_YIELD
#define LUA_YIELD 1
#endif
#ifndef LUA_ERRRUN
#define LUA_ERRRUN 2
#endif
#ifndef LUA_ERRSYNTAX
#define LUA_ERRSYNTAX 3
#endif
#ifndef LUA_ERRMEM
#define LUA_ERRMEM 4
#endif
#ifndef LUA_ERRERR
#define LUA_ERRERR 5
#endif

#define LUA_GCSTOP 0
#define LUA_GCRESTART 1
#define LUA_GCCOLLECT 2
#define LUA_GCCOUNT 3
#define LUA_GCCOUNTB 4
#define LUA_GCSTEP 5
#define LUA_GCSETPAUSE 6
#define LUA_GCSETSTEPMUL 7

extern void fn_01193(lua_State* L, int idx);
extern lua_Integer fn_01204(lua_State* L, int idx);
extern int fn_01438(lua_State* L, const char* what, lua_Debug* ar);

extern int fn_01225(lua_State* L, int obj, const char* e);
extern const char* fn_01228(lua_State* L, int numArg, size_t* l);
extern lua_Integer fn_01227(lua_State* L, int numArg);
extern void fn_01226(lua_State* L, int narg);

#define lua_replace fn_01193
#define lua_getinfo fn_01438

#define luaL_callmeta fn_01225
#define luaL_checklstring fn_01228
#define luaL_checkinteger fn_01227
#define luaL_checkany fn_01226

#define lua_pop(L, n) lua_settop(L, -(n) - 1)
#define lua_newtable(L) lua_createtable(L, 0, 0)
#define lua_pushcfunction(L, f) lua_pushcclosure(L, (f), 0)
#define lua_pushliteral(L, s) lua_pushlstring(L, "" s, (sizeof(s) / sizeof(char)) - 1)
#define lua_setglobal(L, s) lua_setfield(L, LUA_GLOBALSINDEX, (s))
#define lua_getglobal(L, s) lua_getfield(L, LUA_GLOBALSINDEX, (s))
#define lua_tostring(L, i) lua_tolstring(L, (i), NULL)
#define lua_isfunction(L, n) (lua_type(L, (n)) == LUA_TFUNCTION)
#define lua_istable(L, n) (lua_type(L, (n)) == LUA_TTABLE)
#define lua_isboolean(L, n) (lua_type(L, (n)) == LUA_TBOOLEAN)
#define lua_isnil(L, n) (lua_type(L, (n)) == LUA_TNIL)
#define lua_isnone(L, n) (lua_type(L, (n)) == LUA_TNONE)
#define lua_isnoneornil(L, n) (lua_type(L, (n)) <= 0)
#define lua_getgccount(L) lua_gc(L, LUA_GCCOUNT, 0)

#define luaL_argcheck(L, cond, numarg, extramsg) ((void)((cond) || luaL_argerror(L, (numarg), (extramsg))))
#define luaL_checkstring(L, n) (luaL_checklstring(L, (n), NULL))
#define luaL_optstring(L, n, d) (luaL_optlstring(L, (n), (d), NULL))
#define luaL_checkint(L, n) ((int)luaL_checkinteger(L, (n)))
#define luaL_optint(L, n, d) ((int)luaL_optinteger(L, (n), (d)))
#define luaL_checklong(L, n) ((long)luaL_checkinteger(L, (n)))
#define luaL_optlong(L, n, d) ((long)luaL_optinteger(L, (n), (d)))
#define luaL_typename(L, i) lua_typename(L, lua_type(L, (i)))
#define luaL_getmetatable(L, n) (lua_getfield(L, LUA_REGISTRYINDEX, (n)))
#define luaL_opt(L, f, n, d) (lua_isnoneornil(L, (n)) ? (d) : f(L, (n)))
#define luaL_getn(L, i) ((int)lua_objlen(L, (i)))
#define luaL_setn(L, i, j) ((void)0)
#define luaL_addchar(B, c) ((void)((B)->p < ((B)->buffer + LUAL_BUFFERSIZE) || luaL_prepbuffer(B)), (*(B)->p++ = (char)(c)))
#define luaL_addsize(B, n) ((B)->p += (n))
