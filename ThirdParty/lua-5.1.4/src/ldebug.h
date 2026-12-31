#pragma once

#include "lstate.h"

#define pcRel(pc, p) (cast(int, (pc) - (p)->code) - 1)
#define getline(f, pc) (((f)->lineinfo) ? (f)->lineinfo[pc] : 0)
#define resethookcount(L) (L->hookcount = L->basehookcount)

LUAI_FUNC int luaG_checkopenop(Instruction i);
