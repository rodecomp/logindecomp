#pragma once

#include "lua.h"

#define LUAC_VERSION 0x51
#define LUAC_FORMAT 0
#define LUAC_HEADERSIZE 12

struct Proto;

LUAI_FUNC void luaU_header(char* h);
LUAI_FUNC int luaU_dump(lua_State* L, const struct Proto* f, lua_Writer writer, void* data, int strip);
