#ifndef lstate_h
#define lstate_h

#include "lua.h"
#include "lobject.h"
#include "ltm.h"
#include "lzio.h"

struct lua_longjmp;

#define gt(L) (&L->l_gt)
#define registry(L) (&G(L)->l_registry)

typedef struct stringtable {
  /* 0000 */ GCObject **hash;
  /* 0004 */ lu_int32 nuse;
  /* 0008 */ int size;
} stringtable;

typedef struct CallInfo {
  /* 0000 */ StkId base;
  /* 0004 */ StkId func;
  /* 0008 */ StkId top;
  /* 000C */ const Instruction *savedpc;
  /* 0010 */ int nresults;
  /* 0014 */ int tailcalls;
} CallInfo;

typedef struct global_State {
  /* 0000 */ stringtable strt;
  /* 000C */ lua_Alloc frealloc;
  /* 0010 */ void *ud;
  /* 0014 */ lu_byte currentwhite;
  /* 0015 */ lu_byte gcstate;
  /* 0018 */ int sweepstrgc;
  /* 001C */ GCObject *rootgc;
  /* 0020 */ GCObject **sweepgc;
  /* 0024 */ GCObject *gray;
  /* 0028 */ GCObject *grayagain;
  /* 002C */ GCObject *weak;
  /* 0030 */ GCObject *tmudata;
  /* 0034 */ Mbuffer buff;
  /* 0040 */ lu_mem GCthreshold;
  /* 0044 */ lu_mem totalbytes;
  /* 0048 */ lu_mem estimate;
  /* 004C */ lu_mem gcdept;
  /* 0050 */ int gcpause;
  /* 0054 */ int gcstepmul;
  /* 0058 */ lua_CFunction panic;
  /* 0060 */ TValue l_registry;
  /* 0070 */ struct lua_State *mainthread;
  /* 0078 */ UpVal uvhead;
  /* 0098 */ struct Table *mt[NUM_TAGS];
  /* 00BC */ TString *tmname[TM_N];
} global_State;

struct lua_State {
  /* 0000 */ GCObject *next;
  /* 0004 */ lu_byte tt;
  /* 0005 */ lu_byte marked;
  /* 0006 */ lu_byte status;
  /* 0008 */ StkId top;
  /* 000C */ StkId base;
  /* 0010 */ global_State *l_G;
  /* 0014 */ CallInfo *ci;
  /* 0018 */ const Instruction *savedpc;
  /* 001C */ StkId stack_last;
  /* 0020 */ StkId stack;
  /* 0024 */ CallInfo *end_ci;
  /* 0028 */ CallInfo *base_ci;
  /* 002C */ int stacksize;
  /* 0030 */ int size_ci;
  /* 0034 */ unsigned short nCcalls;
  /* 0036 */ unsigned short baseCcalls;
  /* 0038 */ lu_byte hookmask;
  /* 0039 */ lu_byte allowhook;
  /* 003C */ int basehookcount;
  /* 0040 */ int hookcount;
  /* 0044 */ lua_Hook hook;
  /* 0048 */ TValue l_gt;
  /* 0058 */ TValue env;
  /* 0068 */ GCObject *openupval;
  /* 006C */ GCObject *gclist;
  /* 0070 */ struct lua_longjmp *errorJmp;
  /* 0074 */ ptrdiff_t errfunc;
};

#define G(L) (L->l_G)

union GCObject {
  GCheader gch;
  union TString ts;
  union Udata u;
  union Closure cl;
  struct Table h;
  struct Proto p;
  struct UpVal uv;
  struct lua_State th;
};

#define rawgco2ts(o) check_exp((o)->gch.tt == LUA_TSTRING, &((o)->ts))
#define gco2ts(o) (&rawgco2ts(o)->tsv)
#define rawgco2u(o) check_exp((o)->gch.tt == LUA_TUSERDATA, &((o)->u))
#define gco2u(o) (&rawgco2u(o)->uv)
#define gco2cl(o) check_exp((o)->gch.tt == LUA_TFUNCTION, &((o)->cl))
#define gco2h(o) check_exp((o)->gch.tt == LUA_TTABLE, &((o)->h))
#define gco2p(o) check_exp((o)->gch.tt == LUA_TPROTO, &((o)->p))
#define gco2uv(o) check_exp((o)->gch.tt == LUA_TUPVAL, &((o)->uv))
#define ngcotouv(o) check_exp((o) == NULL || (o)->gch.tt == LUA_TUPVAL, &((o)->uv))
#define gco2th(o) check_exp((o)->gch.tt == LUA_TTHREAD, &((o)->th))

#define obj2gco(v) (cast(GCObject *, (v)))

#endif
