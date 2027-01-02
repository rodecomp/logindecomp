#include <stddef.h>
#include "lua.h"
#include "lfunc.h"
#include "lgc.h"
#include "lobject.h"
#include "lstate.h"

#define sizeCclosure(n) (cast(int, sizeof(CClosure)) + cast(int, sizeof(TValue) * ((n) - 1)))
#define sizeLclosure(n) (cast(int, sizeof(LClosure)) + cast(int, sizeof(UpVal *) * ((n) - 1)))
#define luaM_malloc(L, s) luaM_realloc_(L, NULL, 0, (s))
#define luaM_new(L, t) cast(t *, luaM_malloc(L, sizeof(t)))
#define luaM_freemem(L, b, s) luaM_realloc_(L, (b), (s), 0)
#define luaM_free(L, b) luaM_freemem(L, b, sizeof(*(b)))
#define luaM_freearray(L, b, n, t) luaM_freemem(L, b, (n) * sizeof(t))

LUAI_FUNC void *luaM_realloc_(lua_State *L, void *block, size_t osize, size_t nsize);

// OFFSET: 0x00431B4F
// FUNCTION: fn_01474
Closure *luaF_newCclosure(lua_State *L, int nelems, Table *e) {
  Closure *c = cast(Closure *, luaM_malloc(L, sizeCclosure(nelems)));
  luaC_link(L, obj2gco(c), LUA_TFUNCTION);
  c->c.isC = 1;
  c->c.env = e;
  c->c.nupvalues = cast_byte(nelems);
  return c;
}

// OFFSET: 0x00431B8F
// FUNCTION: fn_01475
Closure *luaF_newLclosure(lua_State *L, int nelems, Table *e) {
  Closure *c = cast(Closure *, luaM_malloc(L, sizeLclosure(nelems)));
  luaC_link(L, obj2gco(c), LUA_TFUNCTION);
  c->l.isC = 0;
  c->l.env = e;
  c->l.nupvalues = cast_byte(nelems);
  while (nelems--)
    c->l.upvals[nelems] = NULL;
  return c;
}

// OFFSET: 0x00431C3B
// FUNCTION: fn_01477
UpVal *luaF_newupval(lua_State *L) {
  UpVal *uv = luaM_new(L, UpVal);
  luaC_link(L, obj2gco(uv), LUA_TUPVAL);
  uv->v = &uv->u.value;
  setnilvalue(uv->v);
  return uv;
}

// OFFSET: 0x0043198F
// FUNCTION: fn_01469
UpVal *luaF_findupval(lua_State *L, StkId level) {
  global_State *g = G(L);
  GCObject **pp = &L->openupval;
  UpVal *p;
  UpVal *uv;
  while (*pp != NULL && (p = gco2uv(*pp))->v >= level) {
    if (p->v == level) {
      if (isdead(g, obj2gco(p)))
        changewhite(obj2gco(p));
      return p;
    }
    pp = &p->next;
  }

  uv = luaM_new(L, UpVal);
  uv->tt = LUA_TUPVAL;
  uv->marked = luaC_white(g);
  uv->v = level;
  uv->next = *pp;
  *pp = obj2gco(uv);
  uv->u.l.prev = &g->uvhead;
  uv->u.l.next = g->uvhead.u.l.next;
  uv->u.l.next->u.l.prev = uv;
  g->uvhead.u.l.next = uv;
  return uv;
}

// INLINED
static __inline void unlinkupval(UpVal *uv) {
  uv->u.l.next->u.l.prev = uv->u.l.prev;
  uv->u.l.prev->u.l.next = uv->u.l.next;
}

// OFFSET: 0x00431AD7
// FUNCTION: fn_01472
void luaF_freeupval(lua_State *L, UpVal *uv) {
  if (uv->v != &uv->u.value)
    unlinkupval(uv);
  luaM_free(L, uv);
}

// OFFSET: 0x00431913
// FUNCTION: fn_01468
void luaF_close(lua_State *L, StkId level) {
  global_State *g = G(L);
  UpVal *uv;
  while ((uv = ngcotouv(L->openupval)) != NULL && uv->v >= level) {
    L->openupval = uv->next;
    if (isdead(g, obj2gco(uv)))
      luaF_freeupval(L, uv);
    else {
      unlinkupval(uv);
      setobj(L, &uv->u.value, uv->v);
      uv->v = &uv->u.value;
      luaC_linkupval(L, uv);
    }
  }
}

// OFFSET: 0x00431BE2
// FUNCTION: fn_01476
Proto *luaF_newproto(lua_State *L) {
  Proto *f = luaM_new(L, Proto);
  luaC_link(L, obj2gco(f), LUA_TPROTO);
  f->k = NULL;
  f->sizek = 0;
  f->p = NULL;
  f->sizep = 0;
  f->code = NULL;
  f->sizecode = 0;
  f->sizelineinfo = 0;
  f->sizeupvalues = 0;
  f->nups = 0;
  f->upvalues = NULL;
  f->numparams = 0;
  f->is_vararg = 0;
  f->maxstacksize = 0;
  f->lineinfo = NULL;
  f->sizelocvars = 0;
  f->locvars = NULL;
  f->linedefined = 0;
  f->lastlinedefined = 0;
  f->source = NULL;
  return f;
}

// OFFSET: 0x00431A50
// FUNCTION: fn_01471
void luaF_freeproto(lua_State *L, Proto *f) {
  luaM_freearray(L, f->code, f->sizecode, Instruction);
  luaM_freearray(L, f->p, f->sizep, Proto *);
  luaM_freearray(L, f->k, f->sizek, TValue);
  luaM_freearray(L, f->lineinfo, f->sizelineinfo, int);
  luaM_freearray(L, f->locvars, f->sizelocvars, LocVar);
  luaM_freearray(L, f->upvalues, f->sizeupvalues, TString *);
  luaM_free(L, f);
}

// OFFSET: 0x00431A20
// FUNCTION: fn_01470
void luaF_freeclosure(lua_State *L, Closure *c) {
  int size = c->c.isC ? sizeCclosure(c->c.nupvalues) : sizeLclosure(c->l.nupvalues);
  luaM_freemem(L, c, size);
}

// OFFSET: 0x00431B09
// FUNCTION: fn_01473
const char *luaF_getlocalname(const Proto *f, int local_number, int pc) {
  int i;
  for (i = 0; i < f->sizelocvars && f->locvars[i].startpc <= pc; i++) {
    if (pc < f->locvars[i].endpc) {
      local_number--;
      if (local_number == 0)
        return getstr(f->locvars[i].varname);
    }
  }
  return NULL;
}
