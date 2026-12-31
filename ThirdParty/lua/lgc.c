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
