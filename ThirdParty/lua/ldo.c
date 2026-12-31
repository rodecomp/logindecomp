#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include "lua.h"
#include "ldo.h"
#include "lobject.h"
#include "lstate.h"

struct lua_longjmp {
  /* 0000 */ struct lua_longjmp *previous;
  /* 0004 */ luai_jmpbuf b;
  /* 0044 */ volatile int status;
};

// OFFSET: 0x004314AA
// FUNCTION: fn_01456
int luaD_rawrunprotected(lua_State *L, Pfunc f, void *ud) {
  struct lua_longjmp lj;
  lj.status = 0;
  lj.previous = L->errorJmp;
  L->errorJmp = &lj;
  LUAI_TRY(L, &lj,
    (*f)(L, ud);
  );
  L->errorJmp = lj.previous;
  return lj.status;
}
