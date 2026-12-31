#ifndef ldo_h
#define ldo_h

#include "lobject.h"
#include "lstate.h"

typedef void (*Pfunc)(lua_State *L, void *ud);

LUAI_FUNC int luaD_rawrunprotected(lua_State *L, Pfunc f, void *ud);

#endif
