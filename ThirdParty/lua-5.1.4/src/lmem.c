#include <stddef.h>
#include "lua.h"
#include "ldebug.h"
#include "lstate.h"

#define MINSIZEARRAY 4
#define LUA_ERRMEM 4

LUAI_FUNC void* luaM_realloc_(lua_State* L, void* block, size_t osize, size_t nsize);
LUAI_FUNC void* luaM_toobig(lua_State* L);
LUAI_FUNC void luaG_runerror(lua_State* L, const char* fmt, ...);
LUAI_FUNC void luaD_throw(lua_State* L, int errcode);

// OFFSET: 0x0043CE6E
// FUNCTION: fn_01856
void* luaM_growaux_(lua_State* L, void* block, int* size, size_t size_elems, int limit, const char* errormsg) {
  void* newblock;
  int newsize;
  if (*size >= limit / 2) {
    if (*size >= limit) {
      luaG_runerror(L, errormsg);
    }
    newsize = limit;
  } else {
    newsize = (*size) * 2;
    if (newsize < MINSIZEARRAY) {
      newsize = MINSIZEARRAY;
    }
  }
  if ((size_t)newsize + 1 <= MAX_SIZET / size_elems) {
    newblock = luaM_realloc_(L, block, (*size) * size_elems, newsize * size_elems);
  } else {
    newblock = luaM_toobig(L);
  }
  *size = newsize;
  return newblock;
}

// OFFSET: 0x0043CEE0
// FUNCTION: fn_01857
void* luaM_realloc_(lua_State* L, void* block, size_t osize, size_t nsize) {
  global_State* g = G(L);
  block = (*g->frealloc)(g->ud, block, osize, nsize);
  if (block == NULL && nsize > 0) {
    luaD_throw(L, LUA_ERRMEM);
  }
  g->totalbytes = (g->totalbytes - osize) + nsize;
  return block;
}

// OFFSET: 0x0043CF22
// FUNCTION: fn_01858
void* luaM_toobig(lua_State* L) {
  luaG_runerror(L, "memory allocation error: block too big");
  return NULL;
}
