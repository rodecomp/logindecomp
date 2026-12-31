#ifndef lua_h
#define lua_h

#include <stdarg.h>
#include <stddef.h>
#include "luaconf.h"

#define LUA_TNONE (-1)
#define LUA_TNIL 0
#define LUA_TBOOLEAN 1
#define LUA_TLIGHTUSERDATA 2
#define LUA_TNUMBER 3
#define LUA_TSTRING 4
#define LUA_TTABLE 5
#define LUA_TFUNCTION 6
#define LUA_TUSERDATA 7
#define LUA_TTHREAD 8

typedef struct lua_State lua_State;

typedef int (*lua_CFunction)(lua_State *L);
typedef const char *(*lua_Reader)(lua_State *L, void *ud, size_t *sz);
typedef int (*lua_Writer)(lua_State *L, const void *p, size_t sz, void *ud);
typedef void *(*lua_Alloc)(void *ud, void *ptr, size_t osize, size_t nsize);

typedef LUA_NUMBER lua_Number;
typedef LUA_INTEGER lua_Integer;

typedef struct lua_Debug lua_Debug;
typedef void (*lua_Hook)(lua_State *L, lua_Debug *ar);

struct lua_Debug {
  /* 0000 */ int event;
  /* 0004 */ const char *name;
  /* 0008 */ const char *namewhat;
  /* 000C */ const char *what;
  /* 0010 */ const char *source;
  /* 0014 */ int currentline;
  /* 0018 */ int nups;
  /* 001C */ int linedefined;
  /* 0020 */ int lastlinedefined;
  /* 0024 */ char short_src[LUA_IDSIZE];
  /* 0060 */ int i_ci;
};

#endif
