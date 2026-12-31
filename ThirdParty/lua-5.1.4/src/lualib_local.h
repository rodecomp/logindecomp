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

extern lua_State* fn_01170(lua_State* L);
extern void fn_01185(lua_State* L, int idx);
extern void fn_01193(lua_State* L, int idx);
extern int fn_01152(lua_State* L, int sz);
extern int fn_01166(lua_State* L, int idx);
extern int fn_01167(lua_State* L, int idx);
extern int fn_01210(lua_State* L, int idx);
extern const char* fn_01211(lua_State* L, int tp);
extern int fn_01187(lua_State* L, int idx1, int idx2);
extern int fn_01168(lua_State* L, int idx1, int idx2);
extern lua_Number fn_01206(lua_State* L, int idx);
extern lua_Integer fn_01204(lua_State* L, int idx);
extern int fn_01202(lua_State* L, int idx);
extern const char* fn_01205(lua_State* L, int idx, size_t* len);
extern size_t fn_01173(lua_State* L, int idx);
extern lua_CFunction fn_01203(lua_State* L, int idx);
extern void* fn_01209(lua_State* L, int idx);
extern lua_State* fn_01208(lua_State* L, int idx);
extern const void* fn_01207(lua_State* L, int idx);
extern void fn_01180(lua_State* L, const char* s, size_t l);
extern void fn_01183(lua_State* L, const char* s);
extern const char* fn_01177(lua_State* L, const char* fmt, ...);
extern void fn_01176(lua_State* L, lua_CFunction fn, int n);
extern void fn_01159(lua_State* L, int idx, const char* k);
extern void fn_01188(lua_State* L, int idx);
extern void fn_01189(lua_State* L, int idx, int n);
extern void fn_01154(lua_State* L, int narr, int nrec);
extern void* fn_01171(lua_State* L, size_t sz);
extern void fn_01195(lua_State* L, int idx, const char* k);
extern void fn_01190(lua_State* L, int idx);
extern void fn_01191(lua_State* L, int idx, int n);
extern int fn_01197(lua_State* L, int objindex);
extern int fn_01194(lua_State* L, int idx);
extern void fn_01151(lua_State* L, int nargs, int nresults);
extern int fn_01174(lua_State* L, int nargs, int nresults, int errfunc);
extern int fn_01169(lua_State* L, lua_Reader reader, void* dt, const char* chunkname);
extern int fn_01462(lua_State* L, int nresults);
extern int fn_01461(lua_State* L, int narg);
extern int fn_01157(lua_State* L, int what, int data);
extern int fn_01156(lua_State* L);
extern int fn_01172(lua_State* L, int idx);
extern void fn_01153(lua_State* L, int n);
extern int fn_01438(lua_State* L, const char* what, lua_Debug* ar);

extern void fn_01248(lua_State* L, const char* libname, const luaL_Reg* l);
extern int fn_01236(lua_State* L, int obj, const char* e);
extern int fn_01225(lua_State* L, int obj, const char* e);
extern int fn_01223(lua_State* L, int numarg, const char* extramsg);
extern const char* fn_01228(lua_State* L, int numArg, size_t* l);
extern const char* fn_01244(lua_State* L, int numArg, const char* def, size_t* l);
extern lua_Integer fn_01227(lua_State* L, int numArg);
extern lua_Integer fn_01243(lua_State* L, int nArg, lua_Integer def);
extern void fn_01231(lua_State* L, int sz, const char* msg);
extern void fn_01232(lua_State* L, int narg, int t);
extern void fn_01226(lua_State* L, int narg);
extern void* fn_01233(lua_State* L, int ud, const char* tname);
extern void fn_01250(lua_State* L, int lvl);
extern int fn_01234(lua_State* L, const char* fmt, ...);
extern int fn_01230(lua_State* L, int narg, const char* def, const char* const lst[]);
extern int fn_01239(lua_State* L, const char* filename);
extern int fn_01238(lua_State* L, const char* buff, size_t sz, const char* name);
extern char* fn_01246(luaL_Buffer* B);
extern void fn_01220(luaL_Buffer* B, const char* s, size_t l);
extern void fn_01222(luaL_Buffer* B);
extern void fn_01247(luaL_Buffer* B);

#define lua_newthread fn_01170
#define lua_pushvalue fn_01185
#define lua_replace fn_01193
#define lua_checkstack fn_01152
#define lua_isnumber fn_01166
#define lua_isstring fn_01167
#define lua_type fn_01210
#define lua_typename fn_01211
#define lua_rawequal fn_01187
#define lua_lessthan fn_01168
#define lua_tonumber fn_01206
#define lua_toboolean fn_01202
#define lua_tolstring fn_01205
#define lua_objlen fn_01173
#define lua_tocfunction fn_01203
#define lua_touserdata fn_01209
#define lua_tothread fn_01208
#define lua_topointer fn_01207
#define lua_pushlstring fn_01180
#define lua_pushstring fn_01183
#define lua_pushfstring fn_01177
#define lua_pushcclosure fn_01176
#define lua_getfield fn_01159
#define lua_rawget fn_01188
#define lua_rawgeti fn_01189
#define lua_createtable fn_01154
#define lua_newuserdata fn_01171
#define lua_setfield fn_01195
#define lua_rawset fn_01190
#define lua_rawseti fn_01191
#define lua_setmetatable fn_01197
#define lua_setfenv fn_01194
#define lua_call fn_01151
#define lua_pcall fn_01174
#define lua_load fn_01169
#define lua_yield fn_01462
#define lua_resume fn_01461
#define lua_gc fn_01157
#define lua_error fn_01156
#define lua_next fn_01172
#define lua_concat fn_01153
#define lua_getinfo fn_01438

#define luaL_register fn_01248
#define luaL_getmetafield fn_01236
#define luaL_callmeta fn_01225
#define luaL_argerror fn_01223
#define luaL_checklstring fn_01228
#define luaL_optlstring fn_01244
#define luaL_checkinteger fn_01227
#define luaL_optinteger fn_01243
#define luaL_checkstack fn_01231
#define luaL_checktype fn_01232
#define luaL_checkany fn_01226
#define luaL_checkudata fn_01233
#define luaL_where fn_01250
#define luaL_error fn_01234
#define luaL_checkoption fn_01230
#define luaL_loadfile fn_01239
#define luaL_loadbuffer fn_01238
#define luaL_prepbuffer fn_01246
#define luaL_addlstring fn_01220
#define luaL_addvalue fn_01222
#define luaL_pushresult fn_01247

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
