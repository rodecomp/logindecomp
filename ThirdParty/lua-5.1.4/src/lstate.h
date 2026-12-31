#pragma once

#include "lua.h"
#include "lobject.h"
#include "lzio.h"

struct lua_longjmp;

typedef struct CallInfo {
  /* 0000 */ StkId base;
  /* 0004 */ StkId func;
  /* 0008 */ StkId top;
  /* 000C */ const Instruction* savedpc;
  /* 0010 */ int nresults;
  /* 0014 */ int tailcalls;
} CallInfo;

#define curr_func(L) (clvalue(L->ci->func))
#define ci_func(ci) (clvalue((ci)->func))
#define f_isLua(ci) (!ci_func(ci)->c.isC)
#define isLua(ci) (ttisfunction((ci)->func) && f_isLua(ci))

typedef struct global_State global_State;

struct lua_State {
  CommonHeader;
  /* 0006 */ lu_byte status;
  /* 0008 */ StkId top;
  /* 000C */ StkId base;
  /* 0010 */ global_State* l_G;
  /* 0014 */ CallInfo* ci;
  /* 0018 */ const Instruction* savedpc;
  /* 001C */ StkId stack_last;
  /* 0020 */ StkId stack;
  /* 0024 */ CallInfo* end_ci;
  /* 0028 */ CallInfo* base_ci;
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
  /* 0068 */ GCObject* openupval;
  /* 006C */ GCObject* gclist;
  /* 0070 */ struct lua_longjmp* errorJmp;
  /* 0074 */ ptrdiff_t errfunc;
};

union GCObject {
  /* 0000 */ GCheader gch;
  /* 0000 */ union TString ts;
  /* 0000 */ union Udata u;
  /* 0000 */ union Closure cl;
  /* 0000 */ struct Table h;
  /* 0000 */ struct Proto p;
  /* 0000 */ struct UpVal uv;
  /* 0000 */ struct lua_State th;
};
