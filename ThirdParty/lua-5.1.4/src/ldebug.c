#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include "lua.h"
#include "ldebug.h"
#include "lobject.h"
#include "lopcodes.h"
#include "lstate.h"
#include "lapi.h"

#define LUA_ERRRUN 2
#define LUA_ERRERR 5

LUAI_FUNC Table* fn_01517(lua_State* L, int narray, int nhash);
LUAI_FUNC TValue* fn_01521(lua_State* L, Table* t, int key);
LUAI_FUNC const char* luaF_getlocalname(const Proto* func, int local_number, int pc);
LUAI_FUNC void luaD_growstack(lua_State* L, int n);

#define luaD_checkstack(L, n) \
  { \
    if ((char*)L->stack_last - (char*)L->top <= (n) * (int)sizeof(TValue)) { \
      luaD_growstack(L, n); \
    } \
  }

#define setclvalue(L, obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.gc = cast(GCObject*, (x)); \
    i_o->tt = LUA_TFUNCTION; \
  }

int currentpc(lua_State* L, CallInfo* ci);
int currentline(lua_State* L, CallInfo* ci);
void collectvalidlines(lua_State* L, Closure* f);
const char* kname(Proto* p, int c);
const char* getobjname(lua_State* L, CallInfo* ci, int reg, const char** name);
const char* getfuncname(lua_State* L, CallInfo* ci, const char** name);
LUAI_FUNC Instruction fn_01443(Proto* p, int lastpc, int reg);
LUAI_FUNC void luaD_throw(lua_State* L, int errcode);
LUAI_FUNC void luaD_call(lua_State* L, StkId func, int nResults);
void luaG_errormsg(lua_State* L);
Proto* getluaproto(CallInfo* ci);

// OFFSET: 0x004307E1
// FUNCTION: fn_01441
LUA_API int lua_sethook(lua_State* L, lua_Hook func, int mask, int count) {
  if (func == NULL || mask == 0) {
    mask = 0;
    func = NULL;
  }
  L->hook = func;
  L->basehookcount = count;
  resethookcount(L);
  L->hookmask = cast_byte(mask);
  return 1;
}

// OFFSET: 0x00430674
// FUNCTION: fn_01435
LUA_API lua_Hook lua_gethook(lua_State* L) {
  return L->hook;
}

// OFFSET: 0x0043068A
// FUNCTION: fn_01437
LUA_API int lua_gethookmask(lua_State* L) {
  return L->hookmask;
}

// OFFSET: 0x0043067F
// FUNCTION: fn_01436
LUA_API int lua_gethookcount(lua_State* L) {
  return L->basehookcount;
}

// OFFSET: 0x00430781
// FUNCTION: fn_01440
LUA_API int lua_getstack(lua_State* L, int level, lua_Debug* ar) {
  int status;
  CallInfo* ci;
  lua_lock(L);
  for (ci = L->ci; level > 0 && ci > L->base_ci; ci--) {
    level--;
    if (f_isLua(ci)) {
      level -= ci->tailcalls;
    }
  }
  if (level == 0 && ci > L->base_ci) {
    status = 1;
    ar->i_ci = cast_int(ci - L->base_ci);
  } else if (level < 0) {
    status = 1;
    ar->i_ci = 0;
  } else {
    status = 0;
  }
  lua_unlock(L);
  return status;
}

#define check(x) if (!(x)) return 0;

// OFFSET: 0x00430441
// FUNCTION: fn_01429
int luaG_checkopenop(Instruction i) {
  switch (GET_OPCODE(i)) {
    case OP_CALL:
    case OP_TAILCALL:
    case OP_RETURN:
    case OP_SETLIST: {
      check(GETARG_B(i) == 0);
      return 1;
    }
    default:
      return 0;
  }
}

#undef check

// OFFSET: 0x00430013
// FUNCTION: fn_01417
void collectvalidlines(lua_State* L, Closure* f) {
  if (f == NULL || f->c.isC) {
    setnilvalue(L->top);
  } else {
    Table* t = fn_01517(L, 0, 0);
    int i;
    int* lineinfo = f->l.p->lineinfo;
    for (i = 0; i < f->l.p->sizelineinfo; i++) {
      setbvalue(fn_01521(L, t, lineinfo[i]), 1);
    }
    sethvalue(L, L->top, t);
  }
  luaD_checkstack(L, 1);
  L->top++;
}

// OFFSET: 0x004300AB
// FUNCTION: fn_01418
int currentline(lua_State* L, CallInfo* ci) {
  int pc = currentpc(L, ci);
  if (pc < 0) {
    return -1;
  } else {
    return getline(ci_func(ci)->l.p, pc);
  }
}

// OFFSET: 0x004300E1
// FUNCTION: fn_01419
int currentpc(lua_State* L, CallInfo* ci) {
  if (!isLua(ci)) {
    return -1;
  } else {
    if (ci == L->ci) {
      ci->savedpc = L->savedpc;
    }
    return pcRel(ci->savedpc, ci_func(ci)->l.p);
  }
}

// OFFSET: 0x00430120
// FUNCTION: fn_01420
const char* findlocal(lua_State* L, CallInfo* ci, int n) {
  Proto* fp = getluaproto(ci);
  if (fp) {
    int pc = currentpc(L, ci);
    const char* name = luaF_getlocalname(fp, n, pc);
    if (name) {
      return name;
    }
  }
  {
    StkId limit = (ci == L->ci) ? L->top : (ci + 1)->func;
    if (limit - ci->base < n || n <= 0) {
      return NULL;
    } else {
      return "(*temporary)";
    }
  }
}


// OFFSET: 0x00430268
// FUNCTION: fn_01423
Proto* getluaproto(CallInfo* ci) {
  return (isLua(ci) ? ci_func(ci)->l.p : NULL);
}

// OFFSET: 0x0043037F
// FUNCTION: fn_01425
void info_tailcall(lua_Debug* ar) {
  ar->currentline = -1;
  ar->linedefined = -1;
  ar->lastlinedefined = -1;
  ar->namewhat = "";
  ar->name = "";
  ar->source = "=(tail call)";
  ar->what = "tail";
  luaO_chunkid(ar->short_src, ar->source, LUA_IDSIZE);
  ar->nups = 0;
}

// OFFSET: 0x004303C2
// FUNCTION: fn_01426
const char* kname(Proto* p, int c) {
  if (ISK(c) && ttisstring(&p->k[INDEXK(c)])) {
    return svalue(&p->k[INDEXK(c)]);
  } else {
    return "?";
  }
}

// OFFSET: 0x0043073E
// FUNCTION: fn_01439
LUA_API const char* fn_01439(lua_State* L, const lua_Debug* ar, int n) {
  CallInfo* ci = L->base_ci + ar->i_ci;
  const char* name = findlocal(L, ci, n);
  lua_lock(L);
  if (name) {
    luaA_pushobject(L, ci->base + (n - 1));
  }
  lua_unlock(L);
  return name;
}




// OFFSET: 0x00430288
// FUNCTION: fn_01424
const char* getobjname(lua_State* L, CallInfo* ci, int reg, const char** name) {
  Proto* p;
  Instruction i;
  while (isLua(ci)) {
    int pc;
    p = ci_func(ci)->l.p;
    pc = currentpc(L, ci);
    *name = luaF_getlocalname(p, reg + 1, pc);
    if (*name) {
      return "local";
    }
    i = fn_01443(p, pc, reg);
    switch (GET_OPCODE(i)) {
      case OP_MOVE: {
        int a = GETARG_A(i);
        int b = GETARG_B(i);
        if (b < a) {
          reg = b;
          break;
        }
        return NULL;
      }
      case OP_GETUPVAL: {
        *name = (p->upvalues) ? getstr(p->upvalues[GETARG_B(i)]) : "?";
        return "upvalue";
      }
      case OP_GETGLOBAL: {
        *name = svalue(&p->k[GETARG_Bx(i)]);
        return "global";
      }
      case OP_GETTABLE: {
        *name = kname(p, GETARG_C(i));
        return "field";
      }
      case OP_SELF: {
        *name = kname(p, GETARG_C(i));
        return "method";
      }
      default: {
        return NULL;
      }
    }
  }
  return NULL;
}










