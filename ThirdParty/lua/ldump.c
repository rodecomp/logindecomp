#include <stddef.h>
#include "lua.h"
#include "lobject.h"
#include "lstate.h"
#include "lundump.h"

typedef struct {
  /* 0000 */ lua_State *L;
  /* 0004 */ lua_Writer writer;
  /* 0008 */ void *data;
  /* 000C */ int strip;
  /* 0010 */ int status;
} DumpState;

#define DumpMem(b, n, size, D) DumpBlock(b, (n) * (size), D)
#define DumpVar(x, D) DumpMem(&x, 1, sizeof(x), D)
#define DumpVector(v, n, size, D) \
  { \
    int n_ = (n); \
    const void *b_ = (v); \
    DumpInt(n_, D); \
    DumpMem(b_, n_, size, D); \
  }
#define DumpCode(f, D) DumpVector(f->code, f->sizecode, sizeof(Instruction), D)
#define DumpNumber(x, D) \
  { \
    lua_Number v_ = (x); \
    DumpVar(v_, D); \
  }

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

// OFFSET: 0x00433A60
// FUNCTION: fn_01536
void DumpInt(int x, DumpState *D) {
  DumpVar(x, D);
}

// OFFSET: 0x00433A76
// FUNCTION: fn_01537
void DumpString(const TString *s, DumpState *D) {
  if (s == NULL || getstr(s) == NULL) {
    size_t size = 0;
    DumpVar(size, D);
  } else {
    size_t size = s->tsv.len + 1;
    DumpVar(size, D);
    DumpBlock(getstr(s), size, D);
  }
}

void DumpFunction(const Proto *f, const TString *p, DumpState *D);

// OFFSET: 0x00433828
// FUNCTION: fn_01533
void DumpConstants(const Proto *f, DumpState *D) {
  int i, n = f->sizek;
  DumpInt(n, D);
  for (i = 0; i < n; i++) {
    const TValue *o = &f->k[i];
    DumpChar(ttype(o), D);
    switch (ttype(o)) {
      case LUA_TNIL:
        break;
      case LUA_TBOOLEAN:
        DumpChar(bvalue(o), D);
        break;
      case LUA_TNUMBER:
        DumpNumber(nvalue(o), D);
        break;
      case LUA_TSTRING:
        DumpString(rawtsvalue(o), D);
        break;
      default:
        lua_assert(0);
        break;
    }
  }
  n = f->sizep;
  DumpInt(n, D);
  for (i = 0; i < n; i++)
    DumpFunction(f->p[i], f->source, D);
}

// OFFSET: 0x004338EC
// FUNCTION: fn_01534
void DumpDebug(const Proto *f, DumpState *D) {
  int i, n;
  n = (D->strip) ? 0 : f->sizelineinfo;
  DumpVector(f->lineinfo, n, sizeof(int), D);
  n = (D->strip) ? 0 : f->sizelocvars;
  DumpInt(n, D);
  for (i = 0; i < n; i++) {
    DumpString(f->locvars[i].varname, D);
    DumpInt(f->locvars[i].startpc, D);
    DumpInt(f->locvars[i].endpc, D);
  }
  n = (D->strip) ? 0 : f->sizeupvalues;
  DumpInt(n, D);
  for (i = 0; i < n; i++)
    DumpString(f->upvalues[i], D);
}

// OFFSET: 0x004339C9
// FUNCTION: fn_01535
void DumpFunction(const Proto *f, const TString *p, DumpState *D) {
  DumpString((f->source == p || D->strip) ? NULL : f->source, D);
  DumpInt(f->linedefined, D);
  DumpInt(f->lastlinedefined, D);
  DumpChar(f->nups, D);
  DumpChar(f->numparams, D);
  DumpChar(f->is_vararg, D);
  DumpChar(f->maxstacksize, D);
  DumpCode(f, D);
  DumpConstants(f, D);
  DumpDebug(f, D);
}

// OFFSET: 0x00433AC6
// FUNCTION: fn_01538
int luaU_dump(lua_State *L, const Proto *f, lua_Writer writer, void *data, int strip) {
  DumpState D;
  char h[LUAC_HEADERSIZE];
  D.L = L;
  D.writer = writer;
  D.data = data;
  D.strip = strip;
  D.status = 0;
  luaU_header(h);
  DumpBlock(h, LUAC_HEADERSIZE, &D);
  DumpFunction(f, NULL, &D);
  return D.status;
}
