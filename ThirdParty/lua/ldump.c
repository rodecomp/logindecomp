#include <stddef.h>
#include "lua.h"
#include "lobject.h"
#include "lstate.h"

typedef struct {
  /* 0000 */ lua_State *L;
  /* 0004 */ lua_Writer writer;
  /* 0008 */ void *data;
  /* 000C */ int strip;
  /* 0010 */ int status;
} DumpState;

#define DumpMem(b, n, size, D) DumpBlock(b, (n) * (size), D)
#define DumpVar(x, D) DumpMem(&x, 1, sizeof(x), D)

// OFFSET: 0x004337E8
// FUNCTION: fn_01531
void DumpBlock(const void *b, size_t size, DumpState *D) {
  if (D->status == 0) {
    lua_unlock(D->L);
    D->status = (*D->writer)(D->L, b, size, D->data);
    lua_lock(D->L);
  }
}

// OFFSET: 0x0043380C
// FUNCTION: fn_01532
void DumpChar(int y, DumpState *D) {
  char x = (char)y;
  DumpVar(x, D);
}
