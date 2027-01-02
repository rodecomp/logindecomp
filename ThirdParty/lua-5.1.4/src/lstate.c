#include <stddef.h>
#include "ldebug.h"
#include "lstate.h"

#define BASIC_CI_SIZE 8
#define EXTRA_STACK 5
#define BASIC_STACK_SIZE (2 * LUA_MINSTACK)
#define LUAI_EXTRASPACE 0
#define LUAI_GCPAUSE 200
#define LUAI_GCMUL 200
#define MEMERRMSG "not enough memory"

#define state_size(x) (sizeof(x) + LUAI_EXTRASPACE)
#define fromstate(l) (cast(lu_byte*, (l)) - LUAI_EXTRASPACE)
#define tostate(l) (cast(lua_State*, cast(lu_byte*, l) + LUAI_EXTRASPACE))

#define GCSpause 0
#define WHITE0BIT 0
#define WHITE1BIT 1
#define FIXEDBIT 5
#define SFIXEDBIT 6
#define bitmask(b) (1 << (b))
#define bit2mask(b1, b2) (bitmask(b1) | bitmask(b2))
#define WHITEBITS bit2mask(WHITE0BIT, WHITE1BIT)
#define l_setbit(x, b) ((x) |= bitmask(b))
#define set2bits(x, b1, b2) ((x) |= bit2mask(b1, b2))
#define luaC_white(g) cast(lu_byte, (g)->currentwhite & WHITEBITS)
#define luaS_fix(s) l_setbit((s)->tsv.marked, FIXEDBIT)
#define luaS_newliteral(L, s) (luaS_newlstr(L, "" s, (sizeof(s) / sizeof(char)) - 1))

#define obj2gco(v) (cast(GCObject*, (v)))
#define setobj2n setobj

#define luaM_reallocv(L, b, on, n, e) \
  ((cast(size_t, (n) + 1) <= MAX_SIZET / (e)) ? luaM_realloc_(L, (b), (on) * (e), (n) * (e)) : luaM_toobig(L))
#define luaM_freemem(L, b, s) luaM_realloc_(L, (b), (s), 0)
#define luaM_freearray(L, b, n, t) luaM_realloc_(L, (b), (n) * sizeof(t), 0)
#define luaM_malloc(L, t) luaM_realloc_(L, NULL, 0, (t))
#define luaM_newvector(L, n, t) cast(t*, luaM_reallocv(L, NULL, 0, n, sizeof(t)))

#define luaZ_initbuffer(L, buff) ((buff)->buffer = NULL, (buff)->buffsize = 0)
#define luaZ_freebuffer(L, buff) \
  { \
    (buff)->buffer = cast(char*, luaM_reallocv(L, (buff)->buffer, (buff)->buffsize, 0, sizeof(char))); \
    (buff)->buffsize = 0; \
  }

typedef void (*Pfunc)(lua_State* L, void* ud);

typedef struct LG {
  /* 0000 */ lua_State l;
  /* 0078 */ global_State g;
} LG;

LUAI_FUNC void luaC_callGCTM(lua_State* L);
LUAI_FUNC void luaC_freeall(lua_State* L);
LUAI_FUNC void luaC_link(lua_State* L, GCObject* o, lu_byte tt);
LUAI_FUNC size_t luaC_separateudata(lua_State* L, int all);
LUAI_FUNC int luaD_rawrunprotected(lua_State* L, Pfunc f, void* ud);
LUAI_FUNC void luaF_close(lua_State* L, StkId level);
LUAI_FUNC Table* luaH_new(lua_State* L, int narray, int nhash);
LUAI_FUNC void* luaM_realloc_(lua_State* L, void* block, size_t osize, size_t nsize);
LUAI_FUNC void* luaM_toobig(lua_State* L);
LUAI_FUNC TString* luaS_newlstr(lua_State* L, const char* str, size_t l);
LUAI_FUNC void luaS_resize(lua_State* L, int newsize);
LUAI_FUNC void luaT_init(lua_State* L);
LUAI_FUNC void luaX_init(lua_State* L);

// OFFSET: 0x0042FE22
// FUNCTION: fn_01413
void preinit_state(lua_State *L, global_State *g) {
  G(L) = g;
  L->stack = NULL;
  L->stacksize = 0;
  L->errorJmp = NULL;
  L->hook = NULL;
  L->hookmask = 0;
  L->basehookcount = 0;
  L->allowhook = 1;
  resethookcount(L);
  L->openupval = NULL;
  L->size_ci = 0;
  L->nCcalls = L->baseCcalls = 0;
  L->status = 0;
  L->base_ci = L->ci = NULL;
  L->savedpc = NULL;
  L->errfunc = 0;
  setnilvalue(gt(L));
}

// OFFSET: 0x0042FE69
// FUNCTION: fn_01414
static void stack_init(lua_State* L1, lua_State* L) {
  L1->base_ci = luaM_newvector(L, BASIC_CI_SIZE, CallInfo);
  L1->ci = L1->base_ci;
  L1->size_ci = BASIC_CI_SIZE;
  L1->end_ci = L1->base_ci + L1->size_ci - 1;
  L1->stack = luaM_newvector(L, BASIC_STACK_SIZE + EXTRA_STACK, TValue);
  L1->stacksize = BASIC_STACK_SIZE + EXTRA_STACK;
  L1->top = L1->stack;
  L1->stack_last = L1->stack + (L1->stacksize - EXTRA_STACK) - 1;
  L1->ci->func = L1->top;
  setnilvalue(L1->top++);
  L1->base = L1->ci->base = L1->top;
  L1->ci->top = L1->top + LUA_MINSTACK;
}

// OFFSET: 0x0042FC3D
// FUNCTION: fn_01408
static void freestack(lua_State* L, lua_State* L1) {
  luaM_freearray(L, L1->base_ci, L1->size_ci, CallInfo);
  luaM_freearray(L, L1->stack, L1->stacksize, TValue);
}

// OFFSET: 0x0042FBC9
// FUNCTION: fn_01407
static void f_luaopen(lua_State* L, void* ud) {
  global_State* g = G(L);
  UNUSED(ud);
  stack_init(L, L);
  sethvalue(L, gt(L), luaH_new(L, 0, 2));
  sethvalue(L, registry(L), luaH_new(L, 0, 2));
  luaS_resize(L, MINSTRTABSIZE);
  luaT_init(L);
  luaX_init(L);
  luaS_fix(luaS_newliteral(L, MEMERRMSG));
  g->GCthreshold = 4 * g->totalbytes;
}

// OFFSET: 0x0042FB6A
// FUNCTION: fn_01406
static void close_state(lua_State* L) {
  global_State* g = G(L);
  luaF_close(L, L->stack);
  luaC_freeall(L);
  lua_assert(g->rootgc == obj2gco(L));
  lua_assert(g->strt.nuse == 0);
  luaM_freearray(L, G(L)->strt.hash, G(L)->strt.size, TString*);
  luaZ_freebuffer(L, &g->buff);
  freestack(L, L);
  lua_assert(g->totalbytes == sizeof(LG));
  (*g->frealloc)(g->ud, fromstate(L), state_size(LG), 0);
}

// OFFSET: 0x0042FC9C
// FUNCTION: fn_01410
lua_State* luaE_newthread(lua_State* L) {
  lua_State* L1 = tostate(luaM_malloc(L, state_size(lua_State)));
  luaC_link(L, obj2gco(L1), LUA_TTHREAD);
  preinit_state(L1, G(L));
  stack_init(L1, L);
  setobj2n(L, gt(L1), gt(L));
  L1->hookmask = L->hookmask;
  L1->basehookcount = L->basehookcount;
  L1->hook = L->hook;
  resethookcount(L1);
  lua_assert(iswhite(obj2gco(L1)));
  return L1;
}

// OFFSET: 0x0042FC70
// FUNCTION: fn_01409
void luaE_freethread(lua_State* L, lua_State* L1) {
  luaF_close(L1, L1->stack);
  lua_assert(L1->openupval == NULL);
  freestack(L, L1);
  luaM_freemem(L, fromstate(L1), state_size(lua_State));
}

// OFFSET: 0x0042FD50
// FUNCTION: fn_01412
LUA_API lua_State* lua_newstate(lua_Alloc f, void* ud) {
  int i;
  lua_State* L;
  global_State* g;
  void* l = (*f)(ud, NULL, 0, state_size(LG));
  if (l == NULL) {
    return NULL;
  }
  L = tostate(l);
  g = &((LG*)L)->g;
  L->next = NULL;
  L->tt = LUA_TTHREAD;
  g->currentwhite = bit2mask(WHITE0BIT, FIXEDBIT);
  L->marked = luaC_white(g);
  set2bits(L->marked, FIXEDBIT, SFIXEDBIT);
  preinit_state(L, g);
  g->frealloc = f;
  g->ud = ud;
  g->mainthread = L;
  g->uvhead.u.l.prev = &g->uvhead;
  g->uvhead.u.l.next = &g->uvhead;
  g->GCthreshold = 0;
  g->strt.size = 0;
  g->strt.nuse = 0;
  g->strt.hash = NULL;
  setnilvalue(registry(L));
  luaZ_initbuffer(L, &g->buff);
  g->panic = NULL;
  g->gcstate = GCSpause;
  g->rootgc = obj2gco(L);
  g->sweepstrgc = 0;
  g->sweepgc = &g->rootgc;
  g->gray = NULL;
  g->grayagain = NULL;
  g->weak = NULL;
  g->tmudata = NULL;
  g->totalbytes = sizeof(LG);
  g->gcpause = LUAI_GCPAUSE;
  g->gcstepmul = LUAI_GCMUL;
  g->gcdept = 0;
  for (i = 0; i < NUM_TAGS; i++) {
    g->mt[i] = NULL;
  }
  if (luaD_rawrunprotected(L, f_luaopen, NULL) != 0) {
    close_state(L);
    L = NULL;
  }
  return L;
}

// OFFSET: 0x0042FB5C
// FUNCTION: fn_01405
static void callallgcTM(lua_State* L, void* ud) {
  UNUSED(ud);
  luaC_callGCTM(L);
}

// OFFSET: 0x0042FCFB
// FUNCTION: fn_01411
LUA_API void lua_close(lua_State* L) {
  L = G(L)->mainthread;
  lua_lock(L);
  luaF_close(L, L->stack);
  luaC_separateudata(L, 1);
  L->errfunc = 0;
  do {
    L->ci = L->base_ci;
    L->base = L->top = L->ci->base;
    L->nCcalls = L->baseCcalls = 0;
  } while (luaD_rawrunprotected(L, callallgcTM, NULL) != 0);
  lua_assert(G(L)->tmudata == NULL);
  close_state(L);
}
