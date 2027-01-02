#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include "lua.h"
#include "ldo.h"
#include "lobject.h"
#include "lstate.h"
#include "ltm.h"

#define LUA_SIGNATURE "\033Lua"
#define LUA_MULTRET (-1)
#define LUA_YIELD 1
#define LUA_ERRRUN 2
#define LUA_ERRSYNTAX 3
#define LUA_ERRMEM 4
#define LUA_ERRERR 5
#define LUA_HOOKCALL 0
#define LUA_HOOKRET 1
#define LUA_HOOKTAILRET 4
#define LUA_MASKCALL (1 << LUA_HOOKCALL)
#define LUA_MASKRET (1 << LUA_HOOKRET)

#define EXTRA_STACK 5
#define VARARG_NEEDSARG 4
#define MEMERRMSG "not enough memory"
#define condhardstacktests(x) ((void)0)

#define luaD_checkstack(L,n) \
  if ((char *)L->stack_last - (char *)L->top <= (n)*(int)sizeof(TValue)) \
    luaD_growstack(L, n); \
  else condhardstacktests(luaD_reallocstack(L, L->stacksize - EXTRA_STACK - 1));

#define incr_top(L) {luaD_checkstack(L,1); L->top++;}

#define savestack(L,p) ((char *)(p) - (char *)L->stack)
#define restorestack(L,n) ((TValue *)((char *)L->stack + (n)))
#define saveci(L,p) ((char *)(p) - (char *)L->base_ci)
#define restoreci(L,n) ((CallInfo *)((char *)L->base_ci + (n)))

#define PCRLUA 0
#define PCRC 1
#define PCRYIELD 2

#define setnvalue(obj,x) \
  { \
    TValue *i_o = (obj); \
    i_o->value.n = (x); \
    i_o->tt = LUA_TNUMBER; \
  }

#define sethvalue(L,obj,x) \
  { \
    TValue *i_o = (obj); \
    i_o->value.gc = cast(GCObject *, (x)); \
    i_o->tt = LUA_TTABLE; \
  }

#define setsvalue2s(L,obj,x) \
  { \
    TValue *i_o = (obj); \
    i_o->value.gc = cast(GCObject *, (x)); \
    i_o->tt = LUA_TSTRING; \
    checkliveness(G(L), i_o); \
  }

#define setclvalue(L,obj,x) \
  { \
    TValue *i_o = (obj); \
    i_o->value.gc = cast(GCObject *, (x)); \
    i_o->tt = LUA_TFUNCTION; \
    checkliveness(G(L), i_o); \
  }

#define setobjs2s setobj
#define setobj2s setobj
#define setobj2n setobj

#define f_isLua(ci) (!clvalue((ci)->func)->c.isC)
#define curr_func(L) (clvalue(L->ci->func))

#define luaS_newliteral(L, s) (luaS_newlstr(L, "" s, (sizeof(s)/sizeof(char))-1))

#define luaM_reallocv(L,b,on,n,e) \
  ((cast(size_t, (n)+1) <= MAX_SIZET/(e)) ? \
    luaM_realloc_(L, (b), (on)*(e), (n)*(e)) : \
    luaM_toobig(L))

#define luaM_reallocvector(L, v, oldn, n, t) \
  ((v)=cast(t *, luaM_reallocv(L, v, oldn, n, sizeof(t))))

#define luaC_checkGC(L) { \
  if (G(L)->totalbytes >= G(L)->GCthreshold) \
    luaC_step(L); }

#define luaZ_initbuffer(L, buff) ((buff)->buffer = NULL, (buff)->buffsize = 0)
#define luaZ_resizebuffer(L, buff, size) \
  (luaM_reallocvector(L, (buff)->buffer, (buff)->buffsize, size, char), \
   (buff)->buffsize = size)
#define luaZ_freebuffer(L, buff) luaZ_resizebuffer(L, buff, 0)

#define luai_userstateresume(L,n) ((void)L)
#define luai_userstateyield(L,n) ((void)L)

typedef struct Zio ZIO;

struct Zio {
  /* 0000 */ size_t n;
  /* 0004 */ const char *p;
  /* 0008 */ lua_Reader reader;
  /* 000C */ void *data;
  /* 0010 */ lua_State *L;
};

struct lua_longjmp {
  /* 0000 */ struct lua_longjmp *previous;
  /* 0004 */ luai_jmpbuf b;
  /* 0044 */ volatile int status;
};

struct SParser {
  /* 0000 */ ZIO *z;
  /* 0004 */ Mbuffer buff;
  /* 0010 */ const char *name;
};

LUAI_FUNC void luaD_callhook(lua_State *L, int event, int line);
LUAI_FUNC int luaD_precall(lua_State *L, StkId func, int nresults);
LUAI_FUNC void luaD_call(lua_State *L, StkId func, int nResults);
LUAI_FUNC int luaD_pcall(lua_State *L, Pfunc func, void *u, ptrdiff_t oldtop, ptrdiff_t ef);
LUAI_FUNC int luaD_poscall(lua_State *L, StkId firstResult);
LUAI_FUNC void luaD_reallocCI(lua_State *L, int newsize);
LUAI_FUNC void luaD_reallocstack(lua_State *L, int newsize);
LUAI_FUNC void luaD_growstack(lua_State *L, int n);
LUAI_FUNC void luaD_throw(lua_State *L, int errcode);
LUAI_FUNC void luaD_seterrorobj(lua_State *L, int errcode, StkId oldtop);
LUAI_FUNC int lua_resume(lua_State *L, int nargs);
LUAI_FUNC int lua_yield(lua_State *L, int nresults);
LUAI_FUNC int luaZ_lookahead(ZIO *z);
LUAI_FUNC TString *luaS_newlstr(lua_State *L, const char *str, size_t l);
LUAI_FUNC void luaC_step(lua_State *L);
LUAI_FUNC void *luaM_realloc_(lua_State *L, void *block, size_t osize, size_t nsize);
LUAI_FUNC void *luaM_toobig(lua_State *L);
LUAI_FUNC Table *luaH_new(lua_State *L, int narray, int nhash);
LUAI_FUNC TValue *luaH_setnum(lua_State *L, Table *t, int key);
LUAI_FUNC TValue *luaH_setstr(lua_State *L, Table *t, TString *key);
LUAI_FUNC Closure *luaF_newLclosure(lua_State *L, int nelems, Table *e);
LUAI_FUNC UpVal *luaF_newupval(lua_State *L);
LUAI_FUNC void luaG_runerror(lua_State *L, const char *fmt, ...);
LUAI_FUNC void luaG_typeerror(lua_State *L, const TValue *o, const char *opname);
LUAI_FUNC const TValue *luaT_gettmbyobj(lua_State *L, const TValue *o, TMS event);
LUAI_FUNC void restore_stack_limit(lua_State *L);
LUAI_FUNC void resume(lua_State *L, void *ud);
LUAI_FUNC int resume_error(lua_State *L, const char *msg);
LUAI_FUNC StkId tryfuncTM(lua_State *L, StkId func);
LUAI_FUNC void luaF_close(lua_State *L, StkId level);
LUAI_FUNC Proto *luaY_parser(lua_State *L, ZIO *z, Mbuffer *buff, const char *name);
LUAI_FUNC Proto *luaU_undump(lua_State *L, ZIO *z, Mbuffer *buff, const char *name);
LUAI_FUNC void luaV_execute(lua_State *L, int nexeccalls);

static StkId adjust_varargs(lua_State *L, Proto *p, int actual);
static StkId callrethooks(lua_State *L, StkId firstResult);
static CallInfo *growCI(lua_State *L);
void f_parser(lua_State *L, void *ud);
static void resetstack(lua_State *L, int status);

// OFFSET: 0x00430D19
// FUNCTION: fn_01444
static StkId adjust_varargs(lua_State *L, Proto *p, int actual) {
  int i;
  int nfixargs = p->numparams;
  Table *htab = NULL;
  StkId base, fixed;
  for (; actual < nfixargs; ++actual)
    setnilvalue(L->top++);
  if (p->is_vararg & VARARG_NEEDSARG) {
    int nvar = actual - nfixargs;
    luaC_checkGC(L);
    htab = luaH_new(L, nvar, 1);
    for (i = 0; i < nvar; i++)
      setobj2n(L, luaH_setnum(L, htab, i + 1), L->top - nvar + i);
    setnvalue(luaH_setstr(L, htab, luaS_newliteral(L, "n")), cast_num(nvar));
  }
  fixed = L->top - actual;
  base = L->top;
  for (i = 0; i < nfixargs; i++) {
    setobjs2s(L, L->top++, fixed + i);
    setnilvalue(fixed + i);
  }
  if (htab) {
    sethvalue(L, L->top++, htab);
  }
  return base;
}

// OFFSET: 0x00430E4E
// FUNCTION: fn_01445
static StkId callrethooks(lua_State *L, StkId firstResult) {
  ptrdiff_t fr = savestack(L, firstResult);
  luaD_callhook(L, LUA_HOOKRET, -1);
  if (f_isLua(L->ci)) {
    while ((L->hookmask & LUA_MASKRET) && L->ci->tailcalls--)
      luaD_callhook(L, LUA_HOOKTAILRET, -1);
  }
  return restorestack(L, fr);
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

// OFFSET: 0x00430F2A
// FUNCTION: fn_01447
void f_parser(lua_State *L, void *ud) {
  // GLOBAL: gl_00198
  static char signature[] = LUA_SIGNATURE;
  int i;
  Proto *tf;
  Closure *cl;
  struct SParser *p = cast(struct SParser *, ud);
  int c = luaZ_lookahead(p->z);
  luaC_checkGC(L);
  tf = ((c == signature[0]) ? luaU_undump : luaY_parser)(L, p->z, &p->buff, p->name);
  cl = luaF_newLclosure(L, tf->nups, hvalue(gt(L)));
  cl->l.p = tf;
  for (i = 0; i < tf->nups; i++)
    cl->l.upvals[i] = luaF_newupval(L);
  setclvalue(L, L->top, cl);
  incr_top(L);
}

// OFFSET: 0x00430FE6
// FUNCTION: fn_01448
static CallInfo *growCI(lua_State *L) {
  if (L->size_ci > LUAI_MAXCALLS)
    luaD_throw(L, LUA_ERRERR);
  else {
    luaD_reallocCI(L, 2 * L->size_ci);
    if (L->size_ci > LUAI_MAXCALLS)
      luaG_runerror(L, "stack overflow");
  }
  return ++L->ci;
}

// OFFSET: 0x0043102D
// FUNCTION: fn_01449
void luaD_call(lua_State *L, StkId func, int nResults) {
  if (++L->nCcalls >= LUAI_MAXCCALLS) {
    if (L->nCcalls == LUAI_MAXCCALLS)
      luaG_runerror(L, "C stack overflow");
    else if (L->nCcalls >= (LUAI_MAXCCALLS + (LUAI_MAXCCALLS >> 3)))
      luaD_throw(L, LUA_ERRERR);
  }
  if (luaD_precall(L, func, nResults) == PCRLUA)
    luaV_execute(L, 1);
  L->nCcalls--;
  luaC_checkGC(L);
}

// OFFSET: 0x004310AB
// FUNCTION: fn_01450
void luaD_callhook(lua_State *L, int event, int line) {
  lua_Hook hook = L->hook;
  if (hook && L->allowhook) {
    ptrdiff_t top = savestack(L, L->top);
    ptrdiff_t ci_top = savestack(L, L->ci->top);
    lua_Debug ar;
    ar.event = event;
    ar.currentline = line;
    if (event == LUA_HOOKTAILRET)
      ar.i_ci = 0;
    else
      ar.i_ci = cast_int(L->ci - L->base_ci);
    luaD_checkstack(L, LUA_MINSTACK);
    L->ci->top = L->top + LUA_MINSTACK;
    L->allowhook = 0;
    lua_unlock(L);
    (*hook)(L, &ar);
    lua_lock(L);
    L->allowhook = 1;
    L->ci->top = restorestack(L, ci_top);
    L->top = restorestack(L, top);
  }
}

// OFFSET: 0x00431172
// FUNCTION: fn_01451
void luaD_growstack(lua_State *L, int n) {
  if (n <= L->stacksize)
    luaD_reallocstack(L, 2 * L->stacksize);
  else
    luaD_reallocstack(L, L->stacksize + n);
}

// OFFSET: 0x00431198
// FUNCTION: fn_01452
int luaD_pcall(lua_State *L, Pfunc func, void *u, ptrdiff_t old_top, ptrdiff_t ef) {
  int status;
  unsigned short oldnCcalls = L->nCcalls;
  ptrdiff_t old_ci = saveci(L, L->ci);
  lu_byte old_allowhooks = L->allowhook;
  ptrdiff_t old_errfunc = L->errfunc;
  L->errfunc = ef;
  status = luaD_rawrunprotected(L, func, u);
  if (status != 0) {
    StkId oldtop = restorestack(L, old_top);
    luaF_close(L, oldtop);
    luaD_seterrorobj(L, status, oldtop);
    L->nCcalls = oldnCcalls;
    L->ci = restoreci(L, old_ci);
    L->base = L->ci->base;
    L->savedpc = L->ci->savedpc;
    L->allowhook = old_allowhooks;
    restore_stack_limit(L);
  }
  L->errfunc = old_errfunc;
  return status;
}

// OFFSET: 0x00431227
// FUNCTION: fn_01453
int luaD_poscall(lua_State *L, StkId firstResult) {
  StkId res;
  int wanted, i;
  CallInfo *ci;
  if (L->hookmask & LUA_MASKRET)
    firstResult = callrethooks(L, firstResult);
  ci = L->ci--;
  res = ci->func;
  wanted = ci->nresults;
  L->base = (ci - 1)->base;
  L->savedpc = (ci - 1)->savedpc;
  for (i = wanted; i != 0 && firstResult < L->top; i--)
    setobjs2s(L, res++, firstResult++);
  while (i-- > 0)
    setnilvalue(res++);
  L->top = res;
  return (wanted - LUA_MULTRET);
}

// OFFSET: 0x004312B4
// FUNCTION: fn_01454
int luaD_precall(lua_State *L, StkId func, int nresults) {
  LClosure *cl;
  ptrdiff_t funcr;
  if (!ttisfunction(func))
    func = tryfuncTM(L, func);
  funcr = savestack(L, func);
  cl = &clvalue(func)->l;
  L->ci->savedpc = L->savedpc;
  if (!cl->isC) {
    CallInfo *ci;
    StkId st, base;
    Proto *p = cl->p;
    luaD_checkstack(L, p->maxstacksize);
    func = restorestack(L, funcr);
    if (!p->is_vararg) {
      base = func + 1;
      if (L->top > base + p->numparams)
        L->top = base + p->numparams;
    }
    else {
      int nargs = cast_int(L->top - func) - 1;
      base = adjust_varargs(L, p, nargs);
      func = restorestack(L, funcr);
    }
    ci = (L->ci == L->end_ci) ? growCI(L) : (condhardstacktests(luaD_reallocCI(L, L->size_ci)), ++L->ci);
    ci->func = func;
    L->base = ci->base = base;
    ci->top = L->base + p->maxstacksize;
    L->savedpc = p->code;
    ci->tailcalls = 0;
    ci->nresults = nresults;
    for (st = L->top; st < ci->top; st++)
      setnilvalue(st);
    L->top = ci->top;
    if (L->hookmask & LUA_MASKCALL) {
      L->savedpc++;
      luaD_callhook(L, LUA_HOOKCALL, -1);
      L->savedpc--;
    }
    return PCRLUA;
  }
  else {
    CallInfo *ci;
    int n;
    luaD_checkstack(L, LUA_MINSTACK);
    ci = (L->ci == L->end_ci) ? growCI(L) : (condhardstacktests(luaD_reallocCI(L, L->size_ci)), ++L->ci);
    ci->func = restorestack(L, funcr);
    L->base = ci->base = ci->func + 1;
    ci->top = L->top + LUA_MINSTACK;
    ci->nresults = nresults;
    if (L->hookmask & LUA_MASKCALL)
      luaD_callhook(L, LUA_HOOKCALL, -1);
    lua_unlock(L);
    n = (*curr_func(L)->c.f)(L);
    lua_lock(L);
    if (n < 0)
      return PCRYIELD;
    else {
      luaD_poscall(L, L->top - n);
      return PCRC;
    }
  }
}

// OFFSET: 0x00431459
// FUNCTION: fn_01455
int luaD_protectedparser(lua_State *L, ZIO *z, const char *name) {
  struct SParser p;
  int status;
  p.z = z;
  p.name = name;
  luaZ_initbuffer(L, &p.buff);
  status = luaD_pcall(L, f_parser, &p, savestack(L, L->top), L->errfunc);
  luaZ_freebuffer(L, &p.buff);
  return status;
}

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

// OFFSET: 0x00431513
// FUNCTION: fn_01457
void luaD_reallocCI(lua_State *L, int newsize) {
  CallInfo *oldci = L->base_ci;
  luaM_reallocvector(L, L->base_ci, L->size_ci, newsize, CallInfo);
  L->size_ci = newsize;
  L->ci = (L->ci - oldci) + L->base_ci;
  L->end_ci = L->base_ci + L->size_ci - 1;
}

// OFFSET: 0x00431573
// FUNCTION: fn_01458
void luaD_reallocstack(lua_State *L, int newsize) {
  TValue *oldstack = L->stack;
  int realsize = newsize + 1 + EXTRA_STACK;
  luaM_reallocvector(L, L->stack, L->stacksize, realsize, TValue);
  L->stacksize = realsize;
  L->stack_last = L->stack + newsize;
  correctstack(L, oldstack);
}

// OFFSET: 0x004315D0
// FUNCTION: fn_01459
void luaD_seterrorobj(lua_State *L, int errcode, StkId oldtop) {
  switch (errcode) {
    case LUA_ERRMEM: {
      setsvalue2s(L, oldtop, luaS_newliteral(L, MEMERRMSG));
      break;
    }
    case LUA_ERRERR: {
      setsvalue2s(L, oldtop, luaS_newliteral(L, "error in error handling"));
      break;
    }
    case LUA_ERRSYNTAX:
    case LUA_ERRRUN: {
      setobjs2s(L, oldtop, L->top - 1);
      break;
    }
  }
  L->top = oldtop + 1;
}

// OFFSET: 0x00431634
// FUNCTION: fn_01460
void luaD_throw(lua_State *L, int errcode) {
  if (L->errorJmp) {
    L->errorJmp->status = errcode;
    LUAI_THROW(L, L->errorJmp);
  }
  else {
    L->status = cast_byte(errcode);
    if (G(L)->panic) {
      resetstack(L, errcode);
      lua_unlock(L);
      G(L)->panic(L);
    }
    exit(EXIT_FAILURE);
  }
}

// OFFSET: 0x0043167E
// FUNCTION: fn_01461
int lua_resume(lua_State *L, int nargs) {
  int status;
  lua_lock(L);
  if (L->status != LUA_YIELD && (L->status != 0 || L->ci != L->base_ci))
    return resume_error(L, "cannot resume non-suspended coroutine");
  if (L->nCcalls >= LUAI_MAXCCALLS)
    return resume_error(L, "C stack overflow");
  luai_userstateresume(L, nargs);
  L->baseCcalls = ++L->nCcalls;
  status = luaD_rawrunprotected(L, resume, L->top - nargs);
  if (status != 0) {
    L->status = cast_byte(status);
    luaD_seterrorobj(L, status, L->top);
    L->ci->top = L->top;
  }
  else {
    status = L->status;
  }
  --L->nCcalls;
  lua_unlock(L);
  return status;
}

// OFFSET: 0x00431714
// FUNCTION: fn_01462
int lua_yield(lua_State *L, int nresults) {
  luai_userstateyield(L, nresults);
  lua_lock(L);
  if (L->nCcalls > L->baseCcalls)
    luaG_runerror(L, "attempt to yield across metamethod/C-call boundary");
  L->base = L->top - nresults;
  L->status = LUA_YIELD;
  lua_unlock(L);
  return -1;
}

// OFFSET: 0x0043174A
// FUNCTION: fn_01463
static void resetstack(lua_State *L, int status) {
  L->ci = L->base_ci;
  L->base = L->ci->base;
  luaF_close(L, L->base);
  luaD_seterrorobj(L, status, L->base);
  L->nCcalls = L->baseCcalls;
  L->allowhook = 1;
  restore_stack_limit(L);
  L->errfunc = 0;
  L->errorJmp = NULL;
}

// OFFSET: 0x0043178F
// FUNCTION: fn_01464
void restore_stack_limit(lua_State *L) {
  if (L->size_ci > LUAI_MAXCALLS) {
    int inuse = cast_int(L->ci - L->base_ci);
    if (inuse + 1 < LUAI_MAXCALLS)
      luaD_reallocCI(L, LUAI_MAXCALLS);
  }
}

// OFFSET: 0x004317BF
// FUNCTION: fn_01465
void resume(lua_State *L, void *ud) {
  StkId firstArg = cast(StkId, ud);
  CallInfo *ci = L->ci;
  if (L->status == 0) {
    if (luaD_precall(L, firstArg - 1, LUA_MULTRET) != PCRLUA)
      return;
  }
  else {
    L->status = 0;
    if (!f_isLua(ci)) {
      if (luaD_poscall(L, firstArg))
        L->top = L->ci->top;
    }
    else
      L->base = L->ci->base;
  }
  luaV_execute(L, cast_int(L->ci - L->base_ci));
}

// OFFSET: 0x0043182D
// FUNCTION: fn_01466
int resume_error(lua_State *L, const char *msg) {
  L->top = L->ci->base;
  setsvalue2s(L, L->top, luaS_newlstr(L, msg, strlen(msg)));
  incr_top(L);
  lua_unlock(L);
  return LUA_ERRRUN;
}

// OFFSET: 0x00431882
// FUNCTION: fn_01467
StkId tryfuncTM(lua_State *L, StkId func) {
  const TValue *tm = luaT_gettmbyobj(L, func, TM_CALL);
  StkId p;
  ptrdiff_t funcr = savestack(L, func);
  if (!ttisfunction(tm))
    luaG_typeerror(L, func, "call");
  for (p = L->top; p > func; p--)
    setobjs2s(L, p, p - 1);
  incr_top(L);
  func = restorestack(L, funcr);
  setobj2s(L, func, tm);
  return func;
}
