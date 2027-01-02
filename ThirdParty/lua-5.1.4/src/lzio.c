#include <string.h>
#include "lua.h"
#include "llimits.h"
#include "lzio.h"

LUAI_FUNC void* luaM_realloc_(lua_State*, void*, size_t, size_t);
LUAI_FUNC void* luaM_toobig(lua_State*);

// OFFSET: 0x0042FA44
// FUNCTION: fn_01400
int luaZ_fill(ZIO* z) {
  size_t size;
  lua_State* L = z->L;
  const char* buff;
  lua_unlock(L);
  buff = z->reader(L, z->data, &size);
  lua_lock(L);
  if (buff == NULL || size == 0) {
    return EOZ;
  }
  z->n = size - 1;
  z->p = buff;
  return char2int(*(z->p++));
}

// OFFSET: 0x0042FAA0
// FUNCTION: fn_01402
int luaZ_lookahead(ZIO* z) {
  if (z->n == 0) {
    if (luaZ_fill(z) == EOZ) {
      return EOZ;
    } else {
      z->n++;
      z->p--;
    }
  }
  return char2int(*z->p);
}

// OFFSET: 0x0042FA7F
// FUNCTION: fn_01401
void luaZ_init(lua_State* L, ZIO* z, lua_Reader reader, void* data) {
  z->L = L;
  z->reader = reader;
  z->data = data;
  z->n = 0;
  z->p = NULL;
}

// OFFSET: 0x0042FACA
// FUNCTION: fn_01403
char* luaZ_openspace(lua_State* L, Mbuffer* buff, size_t size) {
  if (size > buff->buffsize) {
    size_t newsize = (size >= LUA_MINBUFFER) ? size : LUA_MINBUFFER;
    buff->buffer = (char*)(newsize + 1 <= MAX_SIZET ? luaM_realloc_(L, buff->buffer, buff->buffsize, newsize) : luaM_toobig(L));
    buff->buffsize = newsize;
  }
  return buff->buffer;
}

// OFFSET: 0x0042FB13
// FUNCTION: fn_01404
size_t luaZ_read(ZIO* z, void* b, size_t n) {
  while (n) {
    size_t m;
    if (luaZ_lookahead(z) == EOZ) {
      return n;
    }
    m = (n <= z->n) ? n : z->n;
    memcpy(b, z->p, m);
    z->n -= m;
    z->p += m;
    b = (char*)b + m;
    n -= m;
  }
  return 0;
}
