#include <stdarg.h>
#include <string.h>
#include "lua.h"
#include "lapi.h"
#include "lobject.h"
#include "lstate.h"
#include "ltm.h"
#include "lundump.h"
#include "lvm.h"
#include "lzio.h"

// GLOBAL: gl_00240
static char concat_empty_string;

// GLOBAL: gl_00237
static char upvalue_empty_string;

#define LUA_GCSTOP 0
#define LUA_GCRESTART 1
#define LUA_GCCOLLECT 2
#define LUA_GCCOUNT 3
#define LUA_GCCOUNTB 4
#define LUA_GCSTEP 5
#define LUA_GCSETPAUSE 6
#define LUA_GCSETSTEPMUL 7
#define GCSpause 0
#undef LUAI_MAXCCALLS
#define LUAI_MAXCCALLS 8000

#define api_incr_top(L) \
  { L->top++; }

#define api_checknelems(L, n) api_check(L, (n) <= (L->top - L->base))
#define api_checkvalidindex(L, i) api_check(L, (i) != luaO_nilobject)

#ifndef l_isfalse
#define l_isfalse(o) (ttisnil(o) || (ttisboolean(o) && bvalue(o) == 0))
#endif

#ifndef obj2gco
#define obj2gco(v) (cast(GCObject*, (v)))
#endif

#ifndef tonumber
#define tonumber(o, n) (ttype(o) == LUA_TNUMBER || (((o) = luaV_tonumber(o, n)) != NULL))
#endif

#define WHITE0BIT 0
#define WHITE1BIT 1
#define BLACKBIT 2
#define bitmask(b) (1 << (b))
#define bit2mask(b1, b2) (bitmask(b1) | bitmask(b2))
#define testbits(x, m) ((x) & (m))
#define testbit(x, b) testbits(x, bitmask(b))
#define test2bits(x, b1, b2) testbits(x, (bit2mask(b1, b2)))
#define iswhite(x) test2bits((x)->gch.marked, WHITE0BIT, WHITE1BIT)
#define isblack(x) testbit((x)->gch.marked, BLACKBIT)

LUAI_FUNC const TValue* luaH_getnum(Table* t, int key);
LUAI_FUNC void luaC_barrierf(lua_State* L, GCObject* o, GCObject* v);
LUAI_FUNC void luaC_barrierback(lua_State* L, Table* t);
LUAI_FUNC void luaD_call(lua_State* L, StkId func, int nResults);
LUAI_FUNC void luaD_growstack(lua_State* L, int n);
LUAI_FUNC void luaV_concat(lua_State* L, int total, int last);
LUAI_FUNC Table* luaH_new(lua_State* L, int narray, int nhash);
LUAI_FUNC void luaG_errormsg(lua_State* L);
LUAI_FUNC void luaC_step(lua_State* L);
LUAI_FUNC void luaC_fullgc(lua_State* L);
LUAI_FUNC TString* luaS_newlstr(lua_State* L, const char* str, size_t l);
LUAI_FUNC void luaV_gettable(lua_State* L, const TValue* t, TValue* key, StkId val);
LUAI_FUNC int luaV_lessthan(lua_State* L, const TValue* l, const TValue* r);
LUAI_FUNC int luaD_protectedparser(lua_State* L, ZIO* z, const char* name);
LUAI_FUNC lua_State* luaE_newthread(lua_State* L);
LUAI_FUNC Udata* luaS_newudata(lua_State* L, size_t s, Table* e);
LUAI_FUNC int luaH_next(lua_State* L, Table* t, StkId key);
LUAI_FUNC int luaV_tostring(lua_State* L, StkId obj);
LUAI_FUNC int luaH_getn(Table* t);
LUAI_FUNC int luaD_pcall(lua_State* L, void (*func)(lua_State*, void*), void* u, ptrdiff_t oldtop, ptrdiff_t ef);
LUAI_FUNC Closure* luaF_newCclosure(lua_State* L, int nelems, Table* e);
LUAI_FUNC const char* luaO_pushvfstring(lua_State* L, const char* fmt, va_list argp);
LUAI_FUNC const TValue* luaH_get(Table* t, const TValue* key);
LUAI_FUNC TValue* luaH_set(lua_State* L, Table* t, const TValue* key);
LUAI_FUNC TValue* luaH_setnum(lua_State* L, Table* t, int key);
LUAI_FUNC void luaV_settable(lua_State* L, const TValue* t, TValue* key, StkId val);
LUAI_FUNC void luaG_runerror(lua_State* L, const char* fmt, ...);

#define setobj2t setobj
#define savestack(L, p) ((char*)(p) - (char*)L->stack)
#define setuvalue(L, obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.gc = cast(GCObject*, (x)); \
    i_o->tt = LUA_TUSERDATA; \
  }
#define setclvalue(L, obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.gc = cast(GCObject*, (x)); \
    i_o->tt = LUA_TFUNCTION; \
  }

#define luaC_checkGC(L) \
  { \
    if (G(L)->totalbytes >= G(L)->GCthreshold) { \
      luaC_step(L); \
    } \
  }

#define luaD_checkstack(L, n) \
  { \
    if ((char*)L->stack_last - (char*)L->top <= (n) * (int)sizeof(TValue)) { \
      luaD_growstack(L, n); \
    } \
  }

#define luaC_objbarrier(L, p, o) \
  { \
    if (iswhite(obj2gco(o)) && isblack(obj2gco(p))) { \
      luaC_barrierf(L, obj2gco(p), obj2gco(o)); \
    } \
  }

#define luaC_objbarriert(L, t, o) \
  { \
    if (iswhite(obj2gco(o)) && isblack(obj2gco(t))) { \
      luaC_barrierback(L, t); \
    } \
  }

#define valiswhite(x) (iscollectable(x) && iswhite(gcvalue(x)))

#define luaC_barrier(L, p, v) \
  { \
    if (valiswhite(v) && isblack(obj2gco(p))) { \
      luaC_barrierf(L, obj2gco(p), gcvalue(v)); \
    } \
  }

// OFFSET: 0x004214BF
// FUNCTION: fn_01147
Table* getcurrenv(lua_State* L) {
  if (L->ci == L->base_ci) {
    return hvalue(gt(L));
  } else {
    Closure* func = curr_func(L);
    return func->c.env;
  }
}

// OFFSET: 0x004214DC
// FUNCTION: fn_01148
static TValue* index2adr(lua_State* L, int idx) {
  if (idx > 0) {
    TValue* o = L->base + (idx - 1);
    api_check(L, idx <= L->ci->top - L->base);
    if (o >= L->top) {
      return cast(TValue*, luaO_nilobject);
    } else {
      return o;
    }
  } else if (idx > LUA_REGISTRYINDEX) {
    api_check(L, idx != 0 && -idx <= L->top - L->base);
    return L->top + idx;
  } else {
    switch (idx) {
      case LUA_REGISTRYINDEX:
        return registry(L);
      case LUA_ENVIRONINDEX: {
        Closure* func = curr_func(L);
        sethvalue(L, &L->env, func->c.env);
        return &L->env;
      }
      case LUA_GLOBALSINDEX:
        return gt(L);
      default: {
        Closure* func = curr_func(L);
        idx = LUA_GLOBALSINDEX - idx;
        return (idx <= func->c.nupvalues) ? &func->c.upvalue[idx - 1] : cast(TValue*, luaO_nilobject);
      }
    }
  }
}

// OFFSET: 0x00421583
// FUNCTION: fn_01149
void luaA_pushobject(lua_State* L, const TValue* o) {
  setobj2s(L, L->top, o);
  api_incr_top(L);
}

// OFFSET: 0x004215A7
// FUNCTION: fn_01150
LUA_API lua_CFunction lua_atpanic(lua_State* L, lua_CFunction panicf) {
  lua_CFunction old;
  lua_lock(L);
  old = G(L)->panic;
  G(L)->panic = panicf;
  lua_unlock(L);
  return old;
}

// OFFSET: 0x00421921
// FUNCTION: fn_01162
LUA_API int lua_gettop(lua_State* L) {
  return cast_int(L->top - L->base);
}

// OFFSET: 0x0042197C
// FUNCTION: fn_01164
LUA_API void lua_insert(lua_State* L, int idx) {
  StkId p;
  StkId q;
  lua_lock(L);
  p = index2adr(L, idx);
  api_checkvalidindex(L, p);
  for (q = L->top; q > p; q--) {
    setobjs2s(L, q, q - 1);
  }
  setobjs2s(L, p, L->top);
  lua_unlock(L);
}

// OFFSET: 0x004219C7
// FUNCTION: fn_01165
LUA_API int lua_iscfunction(lua_State* L, int idx) {
  StkId o = index2adr(L, idx);
  return iscfunction(o);
}

// OFFSET: 0x004219EE
// FUNCTION: fn_01166
LUA_API int lua_isnumber(lua_State* L, int idx) {
  TValue n;
  const TValue* o = index2adr(L, idx);
  return tonumber(o, &n);
}

// OFFSET: 0x00421A1E
// FUNCTION: fn_01167
LUA_API int lua_isstring(lua_State* L, int idx) {
  int t = lua_type(L, idx);
  return (t == LUA_TSTRING || t == LUA_TNUMBER);
}

// OFFSET: 0x00421803
// FUNCTION: fn_01158
LUA_API void lua_getfenv(lua_State* L, int idx) {
  StkId o;
  lua_lock(L);
  o = index2adr(L, idx);
  api_checkvalidindex(L, o);
  switch (ttype(o)) {
    case LUA_TFUNCTION:
      sethvalue(L, L->top, clvalue(o)->c.env);
      break;
    case LUA_TUSERDATA:
      sethvalue(L, L->top, uvalue(o)->env);
      break;
    case LUA_TTHREAD:
      setobj2s(L, L->top, gt(thvalue(o)));
      break;
    default:
      setnilvalue(L->top);
      break;
  }
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x004218AB
// FUNCTION: fn_01160
LUA_API int lua_getmetatable(lua_State* L, int objindex) {
  const TValue* obj;
  Table* mt = NULL;
  int res;
  lua_lock(L);
  obj = index2adr(L, objindex);
  switch (ttype(obj)) {
    case LUA_TTABLE:
      mt = hvalue(obj)->metatable;
      break;
    case LUA_TUSERDATA:
      mt = uvalue(obj)->metatable;
      break;
    default:
      mt = G(L)->mt[ttype(obj)];
      break;
  }
  if (mt == NULL) {
    res = 0;
  } else {
    sethvalue(L, L->top, mt);
    api_incr_top(L);
    res = 1;
  }
  lua_unlock(L);
  return res;
}

// OFFSET: 0x00421448
// FUNCTION: fn_01145
static const char* aux_upvalue(StkId fi, int n, TValue** val) {
  Closure* f;
  if (!ttisfunction(fi)) {
    return NULL;
  }
  f = clvalue(fi);
  if (f->c.isC) {
    if (!(1 <= n && n <= f->c.nupvalues)) {
      return NULL;
    }
    *val = &f->c.upvalue[n - 1];
    return &upvalue_empty_string;
  } else {
    Proto* p = f->l.p;
    if (!(1 <= n && n <= p->sizeupvalues)) {
      return NULL;
    }
    *val = f->l.upvals[n - 1]->v;
    return getstr(p->upvalues[n - 1]);
  }
}

// OFFSET: 0x00421932
// FUNCTION: fn_01163
LUA_API const char* lua_getupvalue(lua_State* L, int funcindex, int n) {
  const char* name;
  TValue* val;
  lua_lock(L);
  name = aux_upvalue(index2adr(L, funcindex), n, &val);
  if (name) {
    setobj2s(L, L->top, val);
    api_incr_top(L);
  }
  lua_unlock(L);
  return name;
}

// OFFSET: 0x00421C25
// FUNCTION: fn_01175
LUA_API void lua_pushboolean(lua_State* L, int b) {
  lua_lock(L);
  setbvalue(L->top, (b != 0));
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421CFF
// FUNCTION: fn_01178
LUA_API void lua_pushinteger(lua_State* L, lua_Integer n) {
  lua_lock(L);
  setnvalue(L->top, cast_num(n));
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421D22
// FUNCTION: fn_01179
LUA_API void lua_pushlightuserdata(lua_State* L, void* p) {
  lua_lock(L);
  setpvalue(L->top, p);
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421D7A
// FUNCTION: fn_01181
LUA_API void lua_pushnil(lua_State* L) {
  lua_lock(L);
  setnilvalue(L->top);
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421D8D
// FUNCTION: fn_01182
LUA_API void lua_pushnumber(lua_State* L, lua_Number n) {
  lua_lock(L);
  setnvalue(L->top, n);
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421DDE
// FUNCTION: fn_01184
LUA_API int lua_pushthread(lua_State* L) {
  lua_lock(L);
  setthvalue(L, L->top, L);
  api_incr_top(L);
  lua_unlock(L);
  return (G(L)->mainthread == L);
}

// OFFSET: 0x00421E01
// FUNCTION: fn_01185
LUA_API void lua_pushvalue(lua_State* L, int idx) {
  lua_lock(L);
  setobj2s(L, L->top, index2adr(L, idx));
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421E58
// FUNCTION: fn_01187
LUA_API int lua_rawequal(lua_State* L, int index1, int index2) {
  StkId o1 = index2adr(L, index1);
  StkId o2 = index2adr(L, index2);
  return (o1 == luaO_nilobject || o2 == luaO_nilobject) ? 0 : luaO_rawequalObj(o1, o2);
}

// OFFSET: 0x00421FD6
// FUNCTION: fn_01192
LUA_API void lua_remove(lua_State* L, int idx) {
  StkId p;
  lua_lock(L);
  p = index2adr(L, idx);
  api_checkvalidindex(L, p);
  while (++p < L->top) {
    setobjs2s(L, p - 1, p);
  }
  L->top--;
  lua_unlock(L);
}

// OFFSET: 0x0042201B
// FUNCTION: fn_01193
LUA_API void lua_replace(lua_State* L, int idx) {
  StkId o;
  lua_lock(L);
  api_checknelems(L, 1);
  if (idx == LUA_ENVIRONINDEX && L->ci == L->base_ci) {
    luaG_runerror(L, "no calling environment");
  }
  o = index2adr(L, idx);
  api_checkvalidindex(L, o);
  if (idx == LUA_ENVIRONINDEX) {
    Closure* func = curr_func(L);
    func->c.env = hvalue(L->top - 1);
    luaC_barrier(L, func, L->top - 1);
  } else {
    setobj(L, o, L->top - 1);
    if (idx < LUA_GLOBALSINDEX) {
      luaC_barrier(L, curr_func(L), L->top - 1);
    }
  }
  L->top--;
  lua_unlock(L);
}

// OFFSET: 0x004220D1
// FUNCTION: fn_01194
LUA_API int lua_setfenv(lua_State* L, int idx) {
  StkId o;
  int res = 1;
  lua_lock(L);
  api_checknelems(L, 1);
  o = index2adr(L, idx);
  api_checkvalidindex(L, o);
  api_check(L, ttistable(L->top - 1));
  switch (ttype(o)) {
    case LUA_TFUNCTION:
      clvalue(o)->c.env = hvalue(L->top - 1);
      break;
    case LUA_TUSERDATA:
      uvalue(o)->env = hvalue(L->top - 1);
      break;
    case LUA_TTHREAD:
      sethvalue(L, gt(thvalue(o)), hvalue(L->top - 1));
      break;
    default:
      res = 0;
      break;
  }
  if (res) {
    luaC_objbarrier(L, gcvalue(o), hvalue(L->top - 1));
  }
  L->top--;
  lua_unlock(L);
  return res;
}

// OFFSET: 0x00422196
// FUNCTION: fn_01196
LUA_API void lua_setlevel(lua_State* from, lua_State* to) {
  to->nCcalls = from->nCcalls;
}

// OFFSET: 0x004221A9
// FUNCTION: fn_01197
LUA_API int lua_setmetatable(lua_State* L, int objindex) {
  TValue* obj;
  Table* mt;
  lua_lock(L);
  api_checknelems(L, 1);
  obj = index2adr(L, objindex);
  api_checkvalidindex(L, obj);
  if (ttisnil(L->top - 1)) {
    mt = NULL;
  } else {
    api_check(L, ttistable(L->top - 1));
    mt = hvalue(L->top - 1);
  }
  switch (ttype(obj)) {
    case LUA_TTABLE: {
      hvalue(obj)->metatable = mt;
      if (mt) {
        luaC_objbarriert(L, hvalue(obj), mt);
      }
      break;
    }
    case LUA_TUSERDATA: {
      uvalue(obj)->metatable = mt;
      if (mt) {
        luaC_objbarrier(L, rawuvalue(obj), mt);
      }
      break;
    }
    default: {
      G(L)->mt[ttype(obj)] = mt;
      break;
    }
  }
  L->top--;
  lua_unlock(L);
  return 1;
}

// OFFSET: 0x00422262
// FUNCTION: fn_01199
LUA_API void lua_settop(lua_State* L, int idx) {
  lua_lock(L);
  if (idx >= 0) {
    while (L->top < L->base + idx) {
      setnilvalue(L->top++);
    }
    L->top = L->base + idx;
  } else {
    L->top += idx + 1;
  }
  lua_unlock(L);
}

// OFFSET: 0x004222A6
// FUNCTION: fn_01200
LUA_API const char* lua_setupvalue(lua_State* L, int funcindex, int n) {
  StkId fi;
  TValue* val;
  const char* name;
  lua_lock(L);
  api_checknelems(L, 1);
  fi = index2adr(L, funcindex);
  api_check(L, ttisfunction(fi));
  name = aux_upvalue(fi, n, &val);
  if (name) {
    L->top--;
    setobj(L, val, L->top);
    luaC_barrier(L, gcvalue(fi), L->top);
  }
  lua_unlock(L);
  return name;
}

// OFFSET: 0x0042231B
// FUNCTION: fn_01201
LUA_API int lua_status(lua_State* L) {
  return L->status;
}

// OFFSET: 0x00422327
// FUNCTION: fn_01202
LUA_API int lua_toboolean(lua_State* L, int idx) {
  const TValue* o = index2adr(L, idx);
  return !l_isfalse(o);
}

// OFFSET: 0x00422350
// FUNCTION: fn_01203
LUA_API lua_CFunction lua_tocfunction(lua_State* L, int idx) {
  StkId o = index2adr(L, idx);
  return (!iscfunction(o)) ? NULL : clvalue(o)->c.f;
}

// OFFSET: 0x00422420
// FUNCTION: fn_01206
LUA_API lua_Number lua_tonumber(lua_State* L, int idx) {
  TValue n;
  const TValue* o = index2adr(L, idx);
  if (tonumber(o, &n)) {
    return nvalue(o);
  } else {
    return 0;
  }
}

// OFFSET: 0x00422451
// FUNCTION: fn_01207
LUA_API const void* lua_topointer(lua_State* L, int idx) {
  StkId o = index2adr(L, idx);
  switch (ttype(o)) {
    case LUA_TTABLE:
      return hvalue(o);
    case LUA_TFUNCTION:
      return clvalue(o);
    case LUA_TTHREAD:
      return thvalue(o);
    case LUA_TUSERDATA:
    case LUA_TLIGHTUSERDATA:
      return lua_touserdata(L, idx);
    default:
      return NULL;
  }
}

// OFFSET: 0x0042248C
// FUNCTION: fn_01208
LUA_API lua_State* lua_tothread(lua_State* L, int idx) {
  StkId o = index2adr(L, idx);
  return (!ttisthread(o)) ? NULL : thvalue(o);
}

// OFFSET: 0x004224AA
// FUNCTION: fn_01209
LUA_API void* lua_touserdata(lua_State* L, int idx) {
  StkId o = index2adr(L, idx);
  switch (ttype(o)) {
    case LUA_TUSERDATA:
      return (rawuvalue(o) + 1);
    case LUA_TLIGHTUSERDATA:
      return pvalue(o);
    default:
      return NULL;
  }
}

// OFFSET: 0x004224D7
// FUNCTION: fn_01210
LUA_API int lua_type(lua_State* L, int idx) {
  StkId o = index2adr(L, idx);
  return (o == luaO_nilobject) ? LUA_TNONE : ttype(o);
}

// OFFSET: 0x004224F8
// FUNCTION: fn_01211
LUA_API const char* lua_typename(lua_State* L, int t) {
  UNUSED(L);
  return (t == LUA_TNONE) ? "no value" : luaT_typenames[t];
}

// OFFSET: 0x00422513
// FUNCTION: fn_01212
LUA_API void lua_xmove(lua_State* from, lua_State* to, int n) {
  int i;
  if (from == to) {
    return;
  }
  lua_lock(to);
  from->top -= n;
  for (i = 0; i < n; i++) {
    setobj2s(to, to->top++, from->top + i);
  }
  lua_unlock(to);
}

// OFFSET: 0x00421700
// FUNCTION: fn_01155
LUA_API int lua_dump(lua_State* L, lua_Writer writer, void* data) {
  int status;
  TValue* o;
  lua_lock(L);
  api_checknelems(L, 1);
  o = L->top - 1;
  if (isLfunction(o)) {
    status = luaU_dump(L, clvalue(o)->l.p, writer, data, 0);
  } else {
    status = 1;
  }
  lua_unlock(L);
  return status;
}

// OFFSET: 0x00421ECC
// FUNCTION: fn_01189
LUA_API void lua_rawgeti(lua_State* L, int idx, int n) {
  TValue* o;
  lua_lock(L);
  o = index2adr(L, idx);
  api_check(L, ttistable(o));
  setobj2s(L, L->top, luaH_getnum(hvalue(o), n));
  api_incr_top(L);
  lua_unlock(L);
}

#define setsvalue2s(L, obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.gc = cast(GCObject*, (x)); \
    i_o->tt = LUA_TSTRING; \
  }

// OFFSET: 0x004215BB
// FUNCTION: fn_01151
LUA_API void lua_call(lua_State* L, int nargs, int nresults) {
  lua_lock(L);
  api_checknelems(L, nargs + 1);
  luaD_call(L, L->top - (nargs + 1), nresults);
  if (nresults == LUA_MULTRET && L->top >= L->ci->top) {
    L->ci->top = L->top;
  }
  lua_unlock(L);
}

// OFFSET: 0x004215F4
// FUNCTION: fn_01152
LUA_API int lua_checkstack(lua_State* L, int size) {
  int res = 1;
  lua_lock(L);
  if (size > LUAI_MAXCCALLS || (L->top - L->base) + size > LUAI_MAXCCALLS) {
    res = 0;
  } else if (size > 0) {
    luaD_checkstack(L, size);
    if (L->ci->top < L->top + size) {
      L->ci->top = L->top + size;
    }
  }
  lua_unlock(L);
  return res;
}

// OFFSET: 0x00421654
// FUNCTION: fn_01153
LUA_API void lua_concat(lua_State* L, int n) {
  lua_lock(L);
  api_checknelems(L, n);
  if (n >= 2) {
    luaC_checkGC(L);
    luaV_concat(L, n, cast_int(L->top - L->base) - 1);
    L->top -= n - 1;
  } else if (n == 0) {
    setsvalue2s(L, L->top, luaS_newlstr(L, &concat_empty_string, 0));
    api_incr_top(L);
  }
  lua_unlock(L);
}

// OFFSET: 0x004216C3
// FUNCTION: fn_01154
LUA_API void lua_createtable(lua_State* L, int narray, int nrec) {
  lua_lock(L);
  luaC_checkGC(L);
  sethvalue(L, L->top, luaH_new(L, narray, nrec));
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421733
// FUNCTION: fn_01156
LUA_API int lua_error(lua_State* L) {
  luaG_errormsg(L);
  return 0;
}

// OFFSET: 0x00421743
// FUNCTION: fn_01157
LUA_API int lua_gc(lua_State* L, int what, int data) {
  int res = 0;
  global_State* g = G(L);
  lua_lock(L);
  switch (what) {
    case LUA_GCSTOP: {
      g->GCthreshold = MAX_LUMEM;
      break;
    }
    case LUA_GCRESTART: {
      g->GCthreshold = g->totalbytes;
      break;
    }
    case LUA_GCCOLLECT: {
      luaC_fullgc(L);
      break;
    }
    case LUA_GCCOUNT: {
      res = cast_int(g->totalbytes >> 10);
      break;
    }
    case LUA_GCCOUNTB: {
      res = cast_int(g->totalbytes & 0x3ff);
      break;
    }
    case LUA_GCSTEP: {
      lu_mem a = cast(lu_mem, data) << 10;
      if (a <= g->totalbytes) {
        g->GCthreshold = g->totalbytes - a;
      } else {
        g->GCthreshold = 0;
      }
      while (g->GCthreshold <= g->totalbytes) {
        luaC_step(L);
        if (g->gcstate == GCSpause) {
          res = 1;
          break;
        }
      }
      break;
    }
    case LUA_GCSETPAUSE: {
      res = g->gcpause;
      g->gcpause = data;
      break;
    }
    case LUA_GCSETSTEPMUL: {
      res = g->gcstepmul;
      g->gcstepmul = data;
      break;
    }
    default: {
      res = -1;
    }
  }
  lua_unlock(L);
  return res;
}

// OFFSET: 0x00421860
// FUNCTION: fn_01159
LUA_API void lua_getfield(lua_State* L, int idx, const char* k) {
  StkId t;
  TValue key;
  lua_lock(L);
  t = index2adr(L, idx);
  setsvalue2s(L, &key, luaS_newlstr(L, k, strlen(k)));
  luaV_gettable(L, t, &key, L->top);
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x004218FC
// FUNCTION: fn_01161
LUA_API void lua_gettable(lua_State* L, int idx) {
  StkId t;
  lua_lock(L);
  t = index2adr(L, idx);
  luaV_gettable(L, t, L->top - 1, L->top - 1);
  lua_unlock(L);
}

// OFFSET: 0x00421A41
// FUNCTION: fn_01168
LUA_API int lua_lessthan(lua_State* L, int index1, int index2) {
  StkId o1 = index2adr(L, index1);
  StkId o2 = index2adr(L, index2);
  int i;
  lua_lock(L);
  i = (o1 == luaO_nilobject || o2 == luaO_nilobject) ? 0 : luaV_lessthan(L, o1, o2);
  lua_unlock(L);
  return i;
}

// OFFSET: 0x00421AB8
// FUNCTION: fn_01170
LUA_API lua_State* lua_newthread(lua_State* L) {
  lua_State* L1;
  lua_lock(L);
  luaC_checkGC(L);
  L1 = luaE_newthread(L);
  setthvalue(L, L->top, L1);
  api_incr_top(L);
  lua_unlock(L);
  return L1;
}

// OFFSET: 0x00421A81
// FUNCTION: fn_01169
LUA_API int lua_load(lua_State* L, lua_Reader reader, void* data, const char* chunkname) {
  ZIO z;
  int status;
  lua_lock(L);
  luaZ_init(L, &z, reader, data);
  status = luaD_protectedparser(L, &z, chunkname ? chunkname : "?");
  lua_unlock(L);
  return status;
}

// OFFSET: 0x00421AEB
// FUNCTION: fn_01171
LUA_API void* lua_newuserdata(lua_State* L, size_t size) {
  Udata* u;
  lua_lock(L);
  luaC_checkGC(L);
  u = luaS_newudata(L, size, getcurrenv(L));
  setuvalue(L, L->top, u);
  api_incr_top(L);
  lua_unlock(L);
  return u + 1;
}

// OFFSET: 0x00421B2D
// FUNCTION: fn_01172
LUA_API int lua_next(lua_State* L, int idx) {
  StkId t;
  int more;
  lua_lock(L);
  t = index2adr(L, idx);
  api_check(L, ttistable(t));
  more = luaH_next(L, hvalue(t), L->top - 1);
  if (more) {
    L->top += 1;
  } else {
    L->top -= 1;
  }
  lua_unlock(L);
  return more;
}

// OFFSET: 0x00421B61
// FUNCTION: fn_01173
LUA_API size_t lua_objlen(lua_State* L, int idx) {
  StkId o = index2adr(L, idx);
  size_t l;
  switch (ttype(o)) {
    case LUA_TSTRING: {
      l = tsvalue(o)->len;
      break;
    }
    case LUA_TUSERDATA: {
      l = uvalue(o)->len;
      break;
    }
    case LUA_TTABLE: {
      l = luaH_getn(hvalue(o));
      break;
    }
    case LUA_TNUMBER: {
      if (luaV_tostring(L, o)) {
        l = tsvalue(o)->len;
        break;
      }
    }
    default: {
      l = 0;
    }
  }
  return l;
}

struct CallS {
  StkId func;
  int nresults;
};

// OFFSET: 0x004214A7
// FUNCTION: fn_01146
void f_call(lua_State* L, void* ud) {
  struct CallS* c = cast(struct CallS*, ud);
  luaD_call(L, c->func, c->nresults);
}

// OFFSET: 0x00421BB8
// FUNCTION: fn_01174
LUA_API int lua_pcall(lua_State* L, int nargs, int nresults, int errfunc) {
  struct CallS c;
  int status;
  ptrdiff_t func;
  lua_lock(L);
  api_checknelems(L, nargs + 1);
  if (errfunc == 0) {
    func = 0;
  } else {
    StkId o = index2adr(L, errfunc);
    api_checkvalidindex(L, o);
    func = savestack(L, o);
  }
  c.func = L->top - (nargs + 1);
  c.nresults = nresults;
  status = luaD_pcall(L, f_call, &c, savestack(L, c.func), func);
  if (nresults == LUA_MULTRET && L->top >= L->ci->top) {
    L->ci->top = L->top;
  }
  lua_unlock(L);
  return status;
}

// OFFSET: 0x00421C45
// FUNCTION: fn_01176
LUA_API void lua_pushcclosure(lua_State* L, lua_CFunction fn, int n) {
  Closure* cl;
  lua_lock(L);
  api_checknelems(L, n);
  luaC_checkGC(L);
  cl = luaF_newCclosure(L, n, getcurrenv(L));
  cl->c.f = fn;
  L->top -= n;
  while (n--) {
    setobj2s(L, &cl->c.upvalue[n], L->top + n);
  }
  setclvalue(L, L->top, cl);
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421CD3
// FUNCTION: fn_01177
LUA_API const char* lua_pushfstring(lua_State* L, const char* fmt, ...) {
  const char* ret;
  va_list argp;
  va_start(argp, fmt);
  lua_lock(L);
  luaC_checkGC(L);
  ret = luaO_pushvfstring(L, fmt, argp);
  lua_unlock(L);
  va_end(argp);
  return ret;
}

// OFFSET: 0x00421D3D
// FUNCTION: fn_01180
LUA_API void lua_pushlstring(lua_State* L, const char* s, size_t len) {
  lua_lock(L);
  luaC_checkGC(L);
  setsvalue2s(L, L->top, luaS_newlstr(L, s, len));
  api_incr_top(L);
  lua_unlock(L);
}

// OFFSET: 0x00421DAC
// FUNCTION: fn_01183
LUA_API void lua_pushstring(lua_State* L, const char* s) {
  if (s == NULL) {
    lua_lock(L);
    setnilvalue(L->top);
    api_incr_top(L);
    lua_unlock(L);
  } else {
    lua_pushlstring(L, s, strlen(s));
  }
}

// OFFSET: 0x00421E2D
// FUNCTION: fn_01186
LUA_API const char* lua_pushvfstring(lua_State* L, const char* fmt, va_list argp) {
  const char* ret;
  lua_lock(L);
  luaC_checkGC(L);
  ret = luaO_pushvfstring(L, fmt, argp);
  lua_unlock(L);
  return ret;
}

// OFFSET: 0x00421E94
// FUNCTION: fn_01188
LUA_API void lua_rawget(lua_State* L, int idx) {
  StkId t;
  lua_lock(L);
  t = index2adr(L, idx);
  api_check(L, ttistable(t));
  setobj2s(L, L->top - 1, luaH_get(hvalue(t), L->top - 1));
  lua_unlock(L);
}

// OFFSET: 0x00421F03
// FUNCTION: fn_01190
LUA_API void lua_rawset(lua_State* L, int idx) {
  StkId t;
  lua_lock(L);
  t = index2adr(L, idx);
  api_check(L, ttistable(t));
  setobj2t(L, luaH_set(L, hvalue(t), L->top - 2), L->top - 1);
  if (iscollectable(L->top - 1) && iswhite(gcvalue(L->top - 1)) && isblack(obj2gco(hvalue(t)))) {
    luaC_barrierback(L, hvalue(t));
  }
  L->top -= 2;
  lua_unlock(L);
}

// OFFSET: 0x00421F6D
// FUNCTION: fn_01191
LUA_API void lua_rawseti(lua_State* L, int idx, int n) {
  StkId o;
  lua_lock(L);
  o = index2adr(L, idx);
  api_check(L, ttistable(o));
  setobj2t(L, luaH_setnum(L, hvalue(o), n), L->top - 1);
  if (iscollectable(L->top - 1) && iswhite(gcvalue(L->top - 1)) && isblack(obj2gco(hvalue(o)))) {
    luaC_barrierback(L, hvalue(o));
  }
  L->top--;
  lua_unlock(L);
}


// OFFSET: 0x00422147
// FUNCTION: fn_01195
LUA_API void lua_setfield(lua_State* L, int idx, const char* k) {
  StkId t;
  TValue key;
  lua_lock(L);
  api_checknelems(L, 1);
  t = index2adr(L, idx);
  setsvalue2s(L, &key, luaS_newlstr(L, k, strlen(k)));
  luaV_settable(L, t, &key, L->top - 1);
  L->top--;
  lua_unlock(L);
}

// OFFSET: 0x00422236
// FUNCTION: fn_01198
LUA_API void lua_settable(lua_State* L, int idx) {
  StkId t;
  lua_lock(L);
  api_checknelems(L, 2);
  t = index2adr(L, idx);
  luaV_settable(L, t, L->top - 2, L->top - 1);
  L->top -= 2;
  lua_unlock(L);
}


// OFFSET: 0x00422377
// FUNCTION: fn_01204
LUA_API lua_Integer lua_tointeger(lua_State* L, int idx) {
  TValue n;
  const TValue* o = index2adr(L, idx);
  if (tonumber(o, &n)) {
    lua_Integer res;
    lua_Number num = nvalue(o);
    lua_number2integer(res, num);
    return res;
  } else {
    return 0;
  }
}

// OFFSET: 0x004223B6
// FUNCTION: fn_01205
LUA_API const char* lua_tolstring(lua_State* L, int idx, size_t* len) {
  StkId o = index2adr(L, idx);
  if (!ttisstring(o)) {
    if (!luaV_tostring(L, o)) {
      if (len != NULL) {
        *len = 0;
      }
      return NULL;
    }
    luaC_checkGC(L);
    o = index2adr(L, idx);
  }
  if (len != NULL) {
    *len = tsvalue(o)->len;
  }
  return svalue(o);
}
