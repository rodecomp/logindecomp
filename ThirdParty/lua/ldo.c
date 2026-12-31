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

// OFFSET: 0x00430EA5
// FUNCTION: fn_01446
void correctstack(lua_State *L, TValue *oldstack) {
  CallInfo *ci;
  GCObject *up;
  L->top = L->stack + (L->top - oldstack);
  for (up = L->openupval; up != NULL; up = up->gch.next)
    gco2uv(up)->v = L->stack + (gco2uv(up)->v - oldstack);
  for (ci = L->base_ci; ci <= L->ci; ci++) {
    ci->top = L->stack + (ci->top - oldstack);
    ci->base = L->stack + (ci->base - oldstack);
    ci->func = L->stack + (ci->func - oldstack);
  }
  L->base = L->stack + (L->base - oldstack);
}
