#pragma once

#include "lua.h"
#include "lobject.h"

#define LUAC_HEADERSIZE 12

LUAI_FUNC void luaU_header(char *h);
LUAI_FUNC int luaU_dump(lua_State *L, const Proto *f, lua_Writer writer, void *data, int strip);
