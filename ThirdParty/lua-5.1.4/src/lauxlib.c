#include <stdio.h>
#include <stdlib.h>
#include "lua.h"
#include "lauxlib.h"

typedef struct LoadF {
  /* 0000 */ int extraline;
  /* 0004 */ FILE* f;
  /* 0008 */ char buff[LUAL_BUFFERSIZE];
} LoadF;

typedef struct LoadS {
  /* 0000 */ const char* s;
  /* 0004 */ size_t size;
} LoadS;

// OFFSET: 0x0042267B
// FUNCTION: fn_01217
const char* getF(lua_State* L, void* ud, size_t* size) {
  LoadF* lf = (LoadF*)ud;
  (void)L;
  if (lf->extraline) {
    lf->extraline = 0;
    *size = 1;
    return "\n";
  }
  if (feof(lf->f)) {
    return NULL;
  }
  *size = fread(lf->buff, 1, sizeof(lf->buff), lf->f);
  return (*size > 0) ? lf->buff : NULL;
}

// OFFSET: 0x004226D3
// FUNCTION: fn_01218
const char* getS(lua_State* L, void* ud, size_t* size) {
  LoadS* ls = (LoadS*)ud;
  (void)L;
  if (ls->size == 0) {
    return NULL;
  }
  *size = ls->size;
  ls->size = 0;
  return ls->s;
}

// OFFSET: 0x004226F1
// FUNCTION: fn_01219
void* l_alloc(void* ud, void* ptr, size_t osize, size_t nsize) {
  (void)ud;
  (void)osize;
  if (nsize == 0) {
    free(ptr);
    return NULL;
  }
  return realloc(ptr, nsize);
}

// OFFSET: 0x0042287F
// FUNCTION: fn_01224
LUALIB_API void luaL_buffinit(lua_State* L, luaL_Buffer* B) {
  B->L = L;
  B->p = B->buffer;
  B->lvl = 0;
}
