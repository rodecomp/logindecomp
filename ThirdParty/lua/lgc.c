#include <string.h>
#include "lua.h"
#include "lgc.h"
#include "lobject.h"
#include "lstate.h"
#include "ltable.h"

#define gfasttm(g, et, e) ((et) == NULL ? NULL : ((et)->flags & (1u << (e))) ? NULL : luaT_gettm(et, e, (g)->tmname[e]))
#define fasttm(l, et, e) gfasttm(G(l), et, e)

#define KEYWEAK bitmask(KEYWEAKBIT)
#define VALUEWEAK bitmask(VALUEWEAKBIT)

#define maskmarks cast_byte(~(bitmask(BLACKBIT) | WHITEBITS))

#define makewhite(g, x) ((x)->gch.marked = cast_byte(((x)->gch.marked & maskmarks) | luaC_white(g)))

#define white2gray(x) reset2bits((x)->gch.marked, WHITE0BIT, WHITE1BIT)
#define black2gray(x) resetbit((x)->gch.marked, BLACKBIT)

#define stringmark(s) reset2bits((s)->tsv.marked, WHITE0BIT, WHITE1BIT)

#define isfinalized(u) testbit((u)->marked, FINALIZEDBIT)
#define markfinalized(u) l_setbit((u)->marked, FINALIZEDBIT)

#define markvalue(g, o) \
  { \
    checkconsistency(o); \
    if (iscollectable(o) && iswhite(gcvalue(o))) \
      reallymarkobject(g, gcvalue(o)); \
  }

#define markobject(g, t) \
  { \
    if (iswhite(obj2gco(t))) \
      reallymarkobject(g, obj2gco(t)); \
  }

#define setthreshold(g) (g->GCthreshold = (g->estimate / 100) * g->gcpause)

#define GCSTEPSIZE 1024u
#define GCSWEEPMAX 40
#define GCSWEEPCOST 10
#define GCFINALIZECOST 100

#define sizeCclosure(n) (cast(int, sizeof(CClosure)) + cast(int, sizeof(TValue) * ((n) - 1)))
#define sizeLclosure(n) (cast(int, sizeof(LClosure)) + cast(int, sizeof(UpVal *) * ((n) - 1)))
#define sizestring(s) (sizeof(TString) + ((s)->len + 1) * sizeof(char))
#define sizeudata(u) (sizeof(Udata) + (u)->len)
#define sweepwholelist(L, p) sweeplist(L, p, MAX_LUMEM)
#define luaM_freemem(L, b, s) luaM_realloc_(L, (b), (s), 0)

LUAI_FUNC void *luaM_realloc_(lua_State *L, void *block, size_t osize, size_t nsize);
LUAI_FUNC void luaH_free(lua_State *L, Table *t);
LUAI_FUNC void luaF_freeclosure(lua_State *L, Closure *c);
LUAI_FUNC void luaF_freeproto(lua_State *L, Proto *f);
LUAI_FUNC void luaF_freeupval(lua_State *L, UpVal *uv);
LUAI_FUNC void luaE_freethread(lua_State *L, lua_State *L1);
LUAI_FUNC void luaD_reallocCI(lua_State *L, int newsize);
LUAI_FUNC void luaD_reallocstack(lua_State *L, int newsize);
LUAI_FUNC void luaD_call(lua_State *L, StkId func, int nResults);
LUAI_FUNC void luaS_resize(lua_State *L, int newsize);
LUAI_FUNC void *luaM_toobig(lua_State *L);

#define MINSTRTABSIZE 32
#define LUA_MINBUFFER 32

// OFFSET: 0x0043245D
// FUNCTION: fn_01497
static void reallymarkobject(global_State *g, GCObject *o) {
  lua_assert(iswhite(o) && !isdead(g, o));
  white2gray(o);
  switch (o->gch.tt) {
    case LUA_TSTRING: {
      return;
    }
    case LUA_TUSERDATA: {
      Table *mt = gco2u(o)->metatable;
      gray2black(o);
      if (mt)
        markobject(g, mt);
      markobject(g, gco2u(o)->env);
      return;
    }
    case LUA_TUPVAL: {
      UpVal *uv = gco2uv(o);
      markvalue(g, uv->v);
      if (uv->v == &uv->u.value)
        gray2black(o);
      return;
    }
    case LUA_TFUNCTION: {
      gco2cl(o)->c.gclist = g->gray;
      g->gray = o;
      break;
    }
    case LUA_TTABLE: {
      gco2h(o)->gclist = g->gray;
      g->gray = o;
      break;
    }
    case LUA_TTHREAD: {
      gco2th(o)->gclist = g->gray;
      g->gray = o;
      break;
    }
    case LUA_TPROTO: {
      gco2p(o)->gclist = g->gray;
      g->gray = o;
      break;
    }
    default:
      lua_assert(0);
  }
}

// OFFSET: 0x004322B2
// FUNCTION: fn_01493
void markmt(global_State *g) {
  int i;
  for (i = 0; i < NUM_TAGS; i++)
    if (g->mt[i])
      markobject(g, g->mt[i]);
}

// OFFSET: 0x00432690
// FUNCTION: fn_01500
void traverseclosure(global_State *g, Closure *cl) {
  markobject(g, cl->c.env);
  if (cl->c.isC) {
    int i;
    for (i = 0; i < cl->c.nupvalues; i++)
      markvalue(g, &cl->c.upvalue[i]);
  } else {
    int i;
    lua_assert(cl->l.nupvalues == cl->l.p->nups);
    markobject(g, cl->l.p);
    for (i = 0; i < cl->l.nupvalues; i++)
      markobject(g, cl->l.upvals[i]);
  }
}

// OFFSET: 0x00432725
// FUNCTION: fn_01501
void traverseproto(global_State *g, Proto *f) {
  int i;
  if (f->source)
    stringmark(f->source);
  for (i = 0; i < f->sizek; i++)
    markvalue(g, &f->k[i]);
  for (i = 0; i < f->sizeupvalues; i++) {
    if (f->upvalues[i])
      stringmark(f->upvalues[i]);
  }
  for (i = 0; i < f->sizep; i++) {
    if (f->p[i])
      markobject(g, f->p[i]);
  }
  for (i = 0; i < f->sizelocvars; i++) {
    if (f->locvars[i].varname)
      stringmark(f->locvars[i].varname);
  }
}

// OFFSET: 0x00431FD0
// FUNCTION: fn_01483
static int iscleared(const TValue *o, int iskey) {
  if (!iscollectable(o))
    return 0;
  if (ttisstring(o)) {
    stringmark(rawtsvalue(o));
    return 0;
  }
  return iswhite(gcvalue(o)) || (ttisuserdata(o) && (!iskey && isfinalized(uvalue(o))));
}

// OFFSET: 0x00431E87
// FUNCTION: fn_01481
void cleartable(GCObject *l) {
  while (l) {
    Table *h = gco2h(l);
    int i = h->sizearray;
    lua_assert(testbit(h->marked, VALUEWEAKBIT) || testbit(h->marked, KEYWEAKBIT));
    if (testbit(h->marked, VALUEWEAKBIT)) {
      while (i--) {
        TValue *o = &h->array[i];
        if (iscleared(o, 0))
          setnilvalue(o);
      }
    }
    i = sizenode(h);
    while (i--) {
      Node *n = gnode(h, i);
      if (!ttisnil(gval(n)) && (iscleared(key2tval(n), 1) || iscleared(gval(n), 0))) {
        setnilvalue(gval(n));
        if (iscollectable(key2tval(n)))
          ttype(gkey(n)) = LUA_TDEADKEY;
      }
    }
    l = h->gclist;
  }
}

// OFFSET: 0x004322E4
// FUNCTION: fn_01494
void markroot(lua_State *L) {
  global_State *g = G(L);
  g->gray = NULL;
  g->grayagain = NULL;
  g->weak = NULL;
  markobject(g, g->mainthread);
  markvalue(g, gt(g->mainthread));
  markvalue(g, registry(L));
  markmt(g);
  g->gcstate = GCSpropagate;
}

// OFFSET: 0x00432022
// FUNCTION: fn_01485
void luaC_barrierf(lua_State *L, GCObject *o, GCObject *v) {
  global_State *g = G(L);
  lua_assert(isblack(o) && iswhite(v) && !isdead(g, v) && !isdead(g, o));
  lua_assert(g->gcstate != GCSfinalize && g->gcstate != GCSpause);
  lua_assert(ttype(&o->gch) != LUA_TTABLE);
  if (g->gcstate == GCSpropagate)
    reallymarkobject(g, v);
  else
    makewhite(g, o);
}

// OFFSET: 0x00432007
// FUNCTION: fn_01484
void luaC_barrierback(lua_State *L, Table *t) {
  global_State *g = G(L);
  GCObject *o = obj2gco(t);
  lua_assert(isblack(o) && !isdead(g, o));
  lua_assert(g->gcstate != GCSfinalize && g->gcstate != GCSpause);
  black2gray(o);
  t->gclist = g->grayagain;
  g->grayagain = o;
}

// OFFSET: 0x00432118
// FUNCTION: fn_01489
void luaC_link(lua_State *L, GCObject *o, lu_byte tt) {
  global_State *g = G(L);
  o->gch.next = g->rootgc;
  g->rootgc = o;
  o->gch.marked = luaC_white(g);
  o->gch.tt = tt;
}

// OFFSET: 0x0043213C
// FUNCTION: fn_01490
void luaC_linkupval(lua_State *L, UpVal *uv) {
  global_State *g = G(L);
  GCObject *o = obj2gco(uv);
  o->gch.next = g->rootgc;
  g->rootgc = o;
  if (isgray(o)) {
    if (g->gcstate == GCSpropagate) {
      gray2black(o);
      luaC_barrier(L, uv, uv->v);
    } else {
      makewhite(g, o);
      lua_assert(g->gcstate != GCSfinalize && g->gcstate != GCSpause);
    }
  }
}

// OFFSET: 0x00432195
// FUNCTION: fn_01491
size_t luaC_separateudata(lua_State *L, int all) {
  global_State *g = G(L);
  size_t deadmem = 0;
  GCObject **p = &g->mainthread->next;
  GCObject *curr;
  while ((curr = *p) != NULL) {
    if (!(iswhite(curr) || all) || isfinalized(gco2u(curr)))
      p = &curr->gch.next;
    else if (fasttm(L, gco2u(curr)->metatable, TM_GC) == NULL) {
      markfinalized(gco2u(curr));
      p = &curr->gch.next;
    } else {
      markfinalized(gco2u(curr));
      deadmem += sizeof(Udata) + gco2u(curr)->len;
      *p = curr->gch.next;
      if (g->tmudata == NULL)
        curr->gch.next = curr;
      else {
        curr->gch.next = g->tmudata->gch.next;
        g->tmudata->gch.next = curr;
      }
      g->tmudata = curr;
    }
  }
  return deadmem;
}

// OFFSET: 0x0043289E
// FUNCTION: fn_01503
int traversetable(global_State *g, Table *h) {
  int i;
  int weakkey = 0;
  int weakvalue = 0;
  const TValue *mode;
  if (h->metatable)
    markobject(g, h->metatable);
  mode = gfasttm(g, h->metatable, TM_MODE);
  if (mode && ttisstring(mode)) {
    weakkey = (strchr(svalue(mode), 'k') != NULL);
    weakvalue = (strchr(svalue(mode), 'v') != NULL);
    if (weakkey || weakvalue) {
      h->marked &= ~(KEYWEAK | VALUEWEAK);
      h->marked |= cast_byte((weakkey << KEYWEAKBIT) | (weakvalue << VALUEWEAKBIT));
      h->gclist = g->weak;
      g->weak = obj2gco(h);
    }
  }
  if (weakkey && weakvalue)
    return 1;
  if (!weakvalue) {
    i = h->sizearray;
    while (i--)
      markvalue(g, &h->array[i]);
  }
  i = sizenode(h);
  while (i--) {
    Node *n = gnode(h, i);
    if (ttisnil(gval(n))) {
      if (iscollectable(key2tval(n)))
        ttype(gkey(n)) = LUA_TDEADKEY;
    } else {
      if (!weakkey)
        markvalue(g, key2tval(n));
      if (!weakvalue)
        markvalue(g, gval(n));
    }
  }
  return weakkey || weakvalue;
}

// OFFSET: 0x004327D1
// FUNCTION: fn_01502
void traversestack(global_State *g, lua_State *l) {
  StkId o, lim;
  CallInfo *ci;
  markvalue(g, gt(l));
  lim = l->top;
  for (ci = l->base_ci; ci <= l->ci; ci++) {
    lua_assert(ci->top <= l->stack_last);
    if (lim < ci->top)
      lim = ci->top;
  }
  for (o = l->stack; o < l->top; o++)
    markvalue(g, o);
  for (; o <= lim; o++)
    setnilvalue(o);
  {
    int usedstk = lim - l->stack;
    if (l->size_ci <= LUAI_MAXCALLS) {
      int used = l->ci - l->base_ci;
      if (4 * used < l->size_ci && 16 < l->size_ci)
        luaD_reallocCI(l, l->size_ci / 2);
      if (4 * usedstk < l->stacksize && 90 < l->stacksize)
        luaD_reallocstack(l, l->stacksize / 2);
    }
  }
}

// OFFSET: 0x00432373
// FUNCTION: fn_01496
static l_mem propagatemark(global_State *g) {
  GCObject *o = g->gray;
  lua_assert(isgray(o));
  gray2black(o);
  switch (o->gch.tt) {
    case LUA_TTABLE: {
      Table *h = gco2h(o);
      g->gray = h->gclist;
      if (traversetable(g, h))
        black2gray(o);
      return sizeof(Table) + sizeof(TValue) * h->sizearray + sizeof(Node) * sizenode(h);
    }
    case LUA_TFUNCTION: {
      Closure *cl = gco2cl(o);
      g->gray = cl->c.gclist;
      traverseclosure(g, cl);
      return (cl->c.isC) ? sizeCclosure(cl->c.nupvalues) : sizeLclosure(cl->l.nupvalues);
    }
    case LUA_TTHREAD: {
      lua_State *th = gco2th(o);
      g->gray = th->gclist;
      th->gclist = g->grayagain;
      g->grayagain = o;
      black2gray(o);
      traversestack(g, th);
      return sizeof(lua_State) + sizeof(TValue) * th->stacksize + sizeof(CallInfo) * th->size_ci;
    }
    case LUA_TPROTO: {
      Proto *p = gco2p(o);
      g->gray = p->gclist;
      traverseproto(g, p);
      return sizeof(Proto) + sizeof(Instruction) * p->sizecode + sizeof(Proto *) * p->sizep + sizeof(TValue) * p->sizek +
             sizeof(int) * p->sizelineinfo + sizeof(LocVar) * p->sizelocvars + sizeof(TString *) * p->sizeupvalues;
    }
    default: lua_assert(0); return 0;
  }
}

// OFFSET: 0x0043234F
// FUNCTION: fn_01495
l_mem propagateall(global_State *g) {
  l_mem total = 0;
  while (g->gray)
    total += propagatemark(g);
  return total;
}

// OFFSET: 0x00431F3D
// FUNCTION: fn_01482
static void freeobj(lua_State *L, GCObject *o) {
  switch (o->gch.tt) {
    case LUA_TPROTO: luaF_freeproto(L, gco2p(o)); break;
    case LUA_TFUNCTION: luaF_freeclosure(L, gco2cl(o)); break;
    case LUA_TUPVAL: luaF_freeupval(L, gco2uv(o)); break;
    case LUA_TTABLE: luaH_free(L, gco2h(o)); break;
    case LUA_TTHREAD: {
      lua_assert(gco2th(o) != L && gco2th(o) != G(L)->mainthread);
      luaE_freethread(L, gco2th(o));
      break;
    }
    case LUA_TSTRING: {
      G(L)->strt.nuse--;
      luaM_freemem(L, o, sizestring(gco2ts(o)));
      break;
    }
    case LUA_TUSERDATA: {
      luaM_freemem(L, o, sizeudata(gco2u(o)));
      break;
    }
    default: lua_assert(0);
  }
}

// OFFSET: 0x00432609
// FUNCTION: fn_01499
static GCObject **sweeplist(lua_State *L, GCObject **p, lu_mem count) {
  GCObject *curr;
  global_State *g = G(L);
  int deadmask = otherwhite(g);
  while ((curr = *p) != NULL && count-- > 0) {
    if (curr->gch.tt == LUA_TTHREAD)
      sweepwholelist(L, &gco2th(curr)->openupval);
    if ((curr->gch.marked ^ WHITEBITS) & deadmask) {
      lua_assert(!isdead(g, curr) || testbit(curr->gch.marked, FIXEDBIT));
      makewhite(g, curr);
      p = &curr->gch.next;
    } else {
      lua_assert(isdead(g, curr) || deadmask == bitmask(SFIXEDBIT));
      *p = curr->gch.next;
      if (curr == g->rootgc)
        g->rootgc = curr->gch.next;
      freeobj(L, curr);
    }
  }
  return p;
}

// OFFSET: 0x00431C6C
// FUNCTION: fn_01478
static void GCTM(lua_State *L) {
  global_State *g = G(L);
  GCObject *o = g->tmudata->gch.next;
  const TValue *tm;
  if (o == g->tmudata)
    g->tmudata = NULL;
  else
    g->tmudata->gch.next = o->gch.next;
  o->gch.next = g->mainthread->next;
  g->mainthread->next = o;
  makewhite(g, o);
  tm = fasttm(L, gco2u(o)->metatable, TM_GC);
  if (tm != NULL) {
    lu_byte oldah = L->allowhook;
    lu_mem oldt = g->GCthreshold;
    StkId arg;
    L->allowhook = 0;
    g->GCthreshold = 2 * g->totalbytes;
    setobj(L, L->top, tm);
    arg = L->top + 1;
    arg->value.gc = o;
    arg->tt = LUA_TUSERDATA;
    L->top += 2;
    luaD_call(L, L->top - 2, 0);
    L->allowhook = oldah;
    g->GCthreshold = oldt;
  }
}

// OFFSET: 0x00431D3F
// FUNCTION: fn_01479
static void atomic(lua_State *L) {
  global_State *g = G(L);
  UpVal *uv;
  size_t udsize;
  for (uv = g->uvhead.u.l.next; uv != &g->uvhead; uv = uv->u.l.next) {
    if (isgray(obj2gco(uv)))
      markvalue(g, uv->v);
  }
  propagateall(g);

  g->gray = g->weak;
  g->weak = NULL;
  markobject(g, L);
  markmt(g);
  propagateall(g);
  g->gray = g->grayagain;
  g->grayagain = NULL;
  propagateall(g);

  udsize = luaC_separateudata(L, 0);
  if (g->tmudata) {
    GCObject *o = g->tmudata;
    do {
      o = o->gch.next;
      makewhite(g, o);
      reallymarkobject(g, o);
    } while (o != g->tmudata);
  }
  udsize += propagateall(g);
  cleartable(g->weak);

  g->currentwhite = cast_byte(otherwhite(g));
  g->sweepstrgc = 0;
  g->sweepgc = &g->rootgc;
  g->gcstate = GCSsweepstring;
  g->estimate = g->totalbytes - udsize;
}

// OFFSET: 0x00431E1C
// FUNCTION: fn_01480
static void checkSizes(lua_State *L) {
  global_State *g = G(L);
  if (g->strt.nuse < cast(lu_int32, g->strt.size / 4) && g->strt.size > 2 * MINSTRTABSIZE)
    luaS_resize(L, g->strt.size / 2);
  if (g->buff.buffsize > 2 * LUA_MINBUFFER) {
    size_t newsize = g->buff.buffsize / 2;
    g->buff.buffer = cast(char *, newsize + 1 <= MAX_SIZET ? luaM_realloc_(L, g->buff.buffer, g->buff.buffsize, newsize) : luaM_toobig(L));
    g->buff.buffsize = newsize;
  }
}

// OFFSET: 0x00432516
// FUNCTION: fn_01498
static l_mem singlestep(lua_State *L) {
  global_State *g = G(L);
  switch (g->gcstate) {
    case GCSpause: {
      markroot(L);
      return 0;
    }
    case GCSpropagate: {
      if (g->gray)
        return propagatemark(g);
      else {
        atomic(L);
        return 0;
      }
    }
    case GCSsweepstring: {
      lu_mem old = g->totalbytes;
      sweepwholelist(L, &g->strt.hash[g->sweepstrgc++]);
      if (g->sweepstrgc >= g->strt.size)
        g->gcstate = GCSsweep;
      lua_assert(old >= g->totalbytes);
      g->estimate -= old - g->totalbytes;
      return GCSWEEPCOST;
    }
    case GCSsweep: {
      lu_mem old = g->totalbytes;
      g->sweepgc = sweeplist(L, g->sweepgc, GCSWEEPMAX);
      if (*g->sweepgc == NULL) {
        checkSizes(L);
        g->gcstate = GCSfinalize;
      }
      lua_assert(old >= g->totalbytes);
      g->estimate -= old - g->totalbytes;
      return GCSWEEPMAX * GCSWEEPCOST;
    }
    case GCSfinalize: {
      if (g->tmudata) {
        GCTM(L);
        if (g->estimate > GCFINALIZECOST)
          g->estimate -= GCFINALIZECOST;
        return GCFINALIZECOST;
      } else {
        g->gcstate = GCSpause;
        g->gcdept = 0;
        return 0;
      }
    }
    default: lua_assert(0); return 0;
  }
}

// OFFSET: 0x00432240
// FUNCTION: fn_01492
void luaC_step(lua_State *L) {
  global_State *g = G(L);
  l_mem lim = (GCSTEPSIZE / 100) * g->gcstepmul;
  if (lim == 0)
    lim = (MAX_LUMEM - 1) / 2;
  g->gcdept += g->totalbytes - g->GCthreshold;
  do {
    lim -= singlestep(L);
    if (g->gcstate == GCSpause)
      break;
  } while (lim > 0);
  if (g->gcstate != GCSpause) {
    if (g->gcdept < GCSTEPSIZE)
      g->GCthreshold = g->totalbytes + GCSTEPSIZE;
    else {
      g->gcdept -= GCSTEPSIZE;
      g->GCthreshold = g->totalbytes;
    }
  } else {
    lua_assert(g->totalbytes >= g->estimate);
    setthreshold(g);
  }
}

// OFFSET: 0x004320B1
// FUNCTION: fn_01488
void luaC_fullgc(lua_State *L) {
  global_State *g = G(L);
  if (g->gcstate <= GCSpropagate) {
    g->sweepstrgc = 0;
    g->sweepgc = &g->rootgc;
    g->gray = NULL;
    g->grayagain = NULL;
    g->weak = NULL;
    g->gcstate = GCSsweepstring;
  }
  lua_assert(g->gcstate != GCSpause && g->gcstate != GCSpropagate);
  while (g->gcstate != GCSfinalize) {
    lua_assert(g->gcstate == GCSsweepstring || g->gcstate == GCSsweep);
    singlestep(L);
  }
  markroot(L);
  while (g->gcstate != GCSpause) {
    singlestep(L);
  }
  setthreshold(g);
}

// OFFSET: 0x00432053
// FUNCTION: fn_01486
void luaC_callGCTM(lua_State *L) {
  while (G(L)->tmudata)
    GCTM(L);
}

// OFFSET: 0x0043206F
// FUNCTION: fn_01487
void luaC_freeall(lua_State *L) {
  global_State *g = G(L);
  int i;
  g->currentwhite = WHITEBITS | bitmask(SFIXEDBIT);
  sweepwholelist(L, &g->rootgc);
  for (i = 0; i < g->strt.size; i++)
    sweepwholelist(L, &g->strt.hash[i]);
}
