#ifndef lfunc_h
#define lfunc_h

#include "lobject.h"

LUAI_FUNC const char *luaF_getlocalname(const Proto *func, int local_number, int pc);

#endif
