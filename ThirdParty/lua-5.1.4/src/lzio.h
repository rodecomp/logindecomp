#pragma once

#include "lua.h"

#define EOZ (-1)

typedef struct Zio ZIO;

#define char2int(c) cast(int, cast(unsigned char, (c)))

#define zgetc(z) (((z)->n--) > 0 ? char2int(*(z)->p++) : luaZ_fill(z))

typedef struct Mbuffer {
  /* 0000 */ char* buffer;
  /* 0004 */ size_t n;
  /* 0008 */ size_t buffsize;
} Mbuffer;

struct Zio {
  /* 0000 */ size_t n;
  /* 0004 */ const char* p;
  /* 0008 */ lua_Reader reader;
  /* 000C */ void* data;
  /* 0010 */ lua_State* L;
};

LUAI_FUNC void luaZ_init(lua_State* L, ZIO* z, lua_Reader reader, void* data);
LUAI_FUNC size_t luaZ_read(ZIO* z, void* b, size_t n);
LUAI_FUNC int luaZ_lookahead(ZIO* z);
LUAI_FUNC int luaZ_fill(ZIO* z);
