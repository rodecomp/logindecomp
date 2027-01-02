#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include "lua.h"
#include "ldebug.h"
#include "lobject.h"
#include "lopcodes.h"
#include "lstate.h"
#include "lapi.h"
#include "ltm.h"
#include "lvm.h"

#define LUA_ERRRUN 2
#define LUA_ERRERR 5

LUAI_FUNC const char* luaO_pushvfstring(lua_State* L, const char* fmt, va_list argp);
LUAI_FUNC Table* luaH_new(lua_State* L, int narray, int nhash);
LUAI_FUNC TValue* luaH_setnum(lua_State* L, Table* t, int key);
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

#define restorestack(L, n) ((TValue*)((char*)L->stack + (n)))

static int currentpc(lua_State* L, CallInfo* ci);
static int currentline(lua_State* L, CallInfo* ci);
static void collectvalidlines(lua_State* L, Closure* f);
static const char* kname(Proto* p, int c);
static const char* getobjname(lua_State* L, CallInfo* ci, int reg, const char** name);
static const char* getfuncname(lua_State* L, CallInfo* ci, const char** name);
LUAI_FUNC void luaD_throw(lua_State* L, int errcode);
LUAI_FUNC void luaD_call(lua_State* L, StkId func, int nResults);
void luaG_errormsg(lua_State* L);
static Proto* getluaproto(CallInfo* ci);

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

#define testTMode(op) (luaP_opmodes[op] & (1 << 7))

#define checkreg(pt, reg) check((reg) < (pt)->maxstacksize)

// INLINED
static __forceinline int precheck(const Proto* pt) {
  check(pt->maxstacksize <= MAXSTACK);
  check(pt->numparams + (pt->is_vararg & VARARG_HASARG) <= pt->maxstacksize);
  check(!(pt->is_vararg & VARARG_NEEDSARG) || (pt->is_vararg & VARARG_HASARG));
  check(pt->sizeupvalues <= pt->nups);
  check(pt->sizelineinfo == pt->sizecode || pt->sizelineinfo == 0);
  check(pt->sizecode > 0 && GET_OPCODE(pt->code[pt->sizecode - 1]) == OP_RETURN);
  return 1;
}

#define checkopenop(pt, pc) luaG_checkopenop((pt)->code[(pc) + 1])

// OFFSET: 0x0042FFB8
// FUNCTION: fn_01416
static int checkArgMode(const Proto* pt, int r, enum OpArgMask mode) {
  switch (mode) {
    case OpArgN:
      check(r == 0);
      break;
    case OpArgU:
      break;
    case OpArgR:
      checkreg(pt, r);
      break;
    case OpArgK:
      check(ISK(r) ? INDEXK(r) < pt->sizek : r < pt->maxstacksize);
      break;
  }
  return 1;
}

// OFFSET: 0x0043085D
// FUNCTION: fn_01443
static Instruction symbexec(const Proto* pt, int lastpc, int reg) {
  int pc;
  int last;
  last = pt->sizecode - 1;
  check(precheck(pt));
  for (pc = 0; pc < lastpc; pc++) {
    Instruction i = pt->code[pc];
    OpCode op = GET_OPCODE(i);
    int a = GETARG_A(i);
    int b = 0;
    int c = 0;
    check(op < NUM_OPCODES);
    checkreg(pt, a);
    switch (getOpMode(op)) {
      case iABC: {
        b = GETARG_B(i);
        c = GETARG_C(i);
        check(checkArgMode(pt, b, getBMode(op)));
        check(checkArgMode(pt, c, getCMode(op)));
        break;
      }
      case iABx: {
        b = GETARG_Bx(i);
        if (getBMode(op) == OpArgK) {
          check(b < pt->sizek);
        }
        break;
      }
      case iAsBx: {
        b = GETARG_sBx(i);
        if (getBMode(op) == OpArgR) {
          int dest = pc + 1 + b;
          check(0 <= dest && dest < pt->sizecode);
          if (dest > 0) {
            int j;
            for (j = 0; j < dest; j++) {
              Instruction d = pt->code[dest - 1 - j];
              if (!(GET_OPCODE(d) == OP_SETLIST && GETARG_C(d) == 0)) {
                break;
              }
            }
            check((j & 1) == 0);
          }
        }
        break;
      }
    }
    if (testAMode(op)) {
      if (a == reg) {
        last = pc;
      }
    }
    if (testTMode(op)) {
      check(pc + 2 < pt->sizecode);
      check(GET_OPCODE(pt->code[pc + 1]) == OP_JMP);
    }
    switch (op) {
      case OP_LOADBOOL: {
        if (c == 1) {
          check(pc + 2 < pt->sizecode);
          check(!(GET_OPCODE(pt->code[pc + 1]) == OP_SETLIST && GETARG_C(pt->code[pc + 1]) == 0));
        }
        break;
      }
      case OP_LOADNIL: {
        if (a <= reg && reg <= b) {
          last = pc;
        }
        break;
      }
      case OP_GETUPVAL:
      case OP_SETUPVAL: {
        check(b < pt->nups);
        break;
      }
      case OP_GETGLOBAL:
      case OP_SETGLOBAL: {
        check(ttisstring(&pt->k[b]));
        break;
      }
      case OP_SELF: {
        checkreg(pt, a + 1);
        if (reg == a + 1) {
          last = pc;
        }
        break;
      }
      case OP_CONCAT: {
        check(b < c);
        break;
      }
      case OP_TFORLOOP: {
        check(c >= 1);
        checkreg(pt, a + 2 + c);
        if (reg >= a + 2) {
          last = pc;
        }
        break;
      }
      case OP_FORLOOP:
      case OP_FORPREP:
        checkreg(pt, a + 3);
      case OP_JMP: {
        int dest = pc + 1 + b;
        if (reg != NO_REG && pc < dest && dest <= lastpc) {
          pc += b;
        }
        break;
      }
      case OP_CALL:
      case OP_TAILCALL: {
        if (b != 0) {
          checkreg(pt, a + b - 1);
        }
        c--;
        if (c == LUA_MULTRET) {
          check(checkopenop(pt, pc));
        } else if (c != 0) {
          checkreg(pt, a + c - 1);
        }
        if (reg >= a) {
          last = pc;
        }
        break;
      }
      case OP_RETURN: {
        b--;
        if (b > 0) {
          checkreg(pt, a + b - 1);
        }
        break;
      }
      case OP_SETLIST: {
        if (b > 0) {
          checkreg(pt, a + b);
        }
        if (c == 0) {
          pc++;
          check(pc < pt->sizecode - 1);
        }
        break;
      }
      case OP_CLOSURE: {
        int nup, j;
        check(b < pt->sizep);
        nup = pt->p[b]->nups;
        check(pc + nup < pt->sizecode);
        for (j = 1; j <= nup; j++) {
          OpCode op1 = GET_OPCODE(pt->code[pc + j]);
          check(op1 == OP_GETUPVAL || op1 == OP_MOVE);
        }
        if (reg != NO_REG) {
          pc += nup;
        }
        break;
      }
      case OP_VARARG: {
        check((pt->is_vararg & VARARG_ISVARARG) && !(pt->is_vararg & VARARG_NEEDSARG));
        b--;
        if (b == LUA_MULTRET) {
          check(checkopenop(pt, pc));
        }
        checkreg(pt, a + b - 1);
        break;
      }
      default:
        break;
    }
  }
  return pt->code[last];
}

#undef checkopenop
#undef checkreg
#undef check

// OFFSET: 0x00430422
// FUNCTION: fn_01428
int luaG_checkcode(const Proto* pt) {
  return (symbexec(pt, pt->sizecode, NO_REG) != 0);
}

// OFFSET: 0x00430013
// FUNCTION: fn_01417
static void collectvalidlines(lua_State* L, Closure* f) {
  if (f == NULL || f->c.isC) {
    setnilvalue(L->top);
  } else {
    Table* t = luaH_new(L, 0, 0);
    int i;
    int* lineinfo = f->l.p->lineinfo;
    for (i = 0; i < f->l.p->sizelineinfo; i++) {
      setbvalue(luaH_setnum(L, t, lineinfo[i]), 1);
    }
    sethvalue(L, L->top, t);
  }
  luaD_checkstack(L, 1);
  L->top++;
}

// OFFSET: 0x004300AB
// FUNCTION: fn_01418
static int currentline(lua_State* L, CallInfo* ci) {
  int pc = currentpc(L, ci);
  if (pc < 0) {
    return -1;
  } else {
    return getline(ci_func(ci)->l.p, pc);
  }
}

// OFFSET: 0x004300E1
// FUNCTION: fn_01419
static int currentpc(lua_State* L, CallInfo* ci) {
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
static const char* findlocal(lua_State* L, CallInfo* ci, int n) {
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


// OFFSET: 0x004301EA
// FUNCTION: fn_01422
static const char* getfuncname(lua_State* L, CallInfo* ci, const char** name) {
  Instruction i;
  if ((isLua(ci) && ci->tailcalls > 0) || !isLua(ci - 1)) {
    return NULL;
  }
  ci--;
  i = ci_func(ci)->l.p->code[currentpc(L, ci)];
  if (GET_OPCODE(i) == OP_CALL || GET_OPCODE(i) == OP_TAILCALL || GET_OPCODE(i) == OP_TFORLOOP) {
    return getobjname(L, ci, GETARG_A(i), name);
  } else {
    return NULL;
  }
}

// OFFSET: 0x00430268
// FUNCTION: fn_01423
static Proto* getluaproto(CallInfo* ci) {
  return (isLua(ci) ? ci_func(ci)->l.p : NULL);
}

// OFFSET: 0x0043037F
// FUNCTION: fn_01425
static void info_tailcall(lua_Debug* ar) {
  // GLOBAL: gl_00232
  static char tailcall_empty_string;
  ar->currentline = -1;
  ar->linedefined = -1;
  ar->lastlinedefined = -1;
  ar->namewhat = &tailcall_empty_string;
  ar->name = &tailcall_empty_string;
  ar->source = "=(tail call)";
  ar->what = "tail";
  luaO_chunkid(ar->short_src, ar->source, LUA_IDSIZE);
  ar->nups = 0;
}

// OFFSET: 0x00430180
// FUNCTION: fn_01421
static void funcinfo(lua_Debug* ar, Closure* cl) {
  if (cl->c.isC) {
    ar->source = "=[C]";
    ar->linedefined = -1;
    ar->lastlinedefined = -1;
    ar->what = "C";
  } else {
    ar->source = getstr(cl->l.p->source);
    ar->linedefined = cl->l.p->linedefined;
    ar->lastlinedefined = cl->l.p->lastlinedefined;
    ar->what = (ar->linedefined == 0) ? "main" : "Lua";
  }
  luaO_chunkid(ar->short_src, ar->source, LUA_IDSIZE);
}

// OFFSET: 0x004303C2
// FUNCTION: fn_01426
static const char* kname(Proto* p, int c) {
  if (ISK(c) && ttisstring(&p->k[INDEXK(c)])) {
    return svalue(&p->k[INDEXK(c)]);
  } else {
    return "?";
  }
}

// OFFSET: 0x0043080D
// FUNCTION: fn_01442
LUA_API const char* lua_setlocal(lua_State* L, const lua_Debug* ar, int n) {
  CallInfo* ci = L->base_ci + ar->i_ci;
  const char* name = findlocal(L, ci, n);
  lua_lock(L);
  if (name) {
    setobjs2s(L, ci->base + (n - 1), L->top - 1);
  }
  L->top--;
  lua_unlock(L);
  return name;
}

// OFFSET: 0x0042FEEE
// FUNCTION: fn_01415
static int auxgetinfo(lua_State* L, const char* what, lua_Debug* ar, Closure* f, CallInfo* ci) {
  // GLOBAL: gl_00257
  static char auxgetinfo_empty_namewhat;
  int status = 1;
  if (f == NULL) {
    info_tailcall(ar);
    return status;
  }
  for (; *what; what++) {
    switch (*what) {
      case 'S': {
        funcinfo(ar, f);
        break;
      }
      case 'l': {
        ar->currentline = (ci) ? currentline(L, ci) : -1;
        break;
      }
      case 'u': {
        ar->nups = f->c.nupvalues;
        break;
      }
      case 'n': {
        ar->namewhat = (ci) ? getfuncname(L, ci, &ar->name) : NULL;
        if (ar->namewhat == NULL) {
          ar->namewhat = &auxgetinfo_empty_namewhat;
          ar->name = NULL;
        }
        break;
      }
      case 'L':
      case 'f':
        break;
      default:
        status = 0;
    }
  }
  return status;
}

// OFFSET: 0x00430696
// FUNCTION: fn_01438
LUA_API int lua_getinfo(lua_State* L, const char* what, lua_Debug* ar) {
  int status;
  Closure* f = NULL;
  CallInfo* ci = NULL;
  lua_lock(L);
  if (*what == '>') {
    StkId func = L->top - 1;
    what++;
    f = clvalue(func);
    L->top--;
  } else if (ar->i_ci != 0) {
    ci = L->base_ci + ar->i_ci;
    f = clvalue(ci->func);
  }
  status = auxgetinfo(L, what, ar, f, ci);
  if (strchr(what, 'f')) {
    if (f == NULL) {
      setnilvalue(L->top);
    } else {
      setclvalue(L, L->top, f);
    }
    luaD_checkstack(L, 1);
    L->top++;
  }
  if (strchr(what, 'L')) {
    collectvalidlines(L, f);
  }
  lua_unlock(L);
  return status;
}

// OFFSET: 0x00430493
// FUNCTION: fn_01431
void luaG_errormsg(lua_State* L) {
  if (L->errfunc != 0) {
    StkId errfunc = restorestack(L, L->errfunc);
    if (!ttisfunction(errfunc)) {
      luaD_throw(L, LUA_ERRERR);
    }
    setobjs2s(L, L->top, L->top - 1);
    setobjs2s(L, L->top - 1, errfunc);
    luaD_checkstack(L, 1);
    L->top++;
    luaD_call(L, L->top - 2, 1);
  }
  luaD_throw(L, LUA_ERRRUN);
}

// INLINED
static __forceinline void addinfo(lua_State* L, const char* msg) {
  CallInfo* ci = L->ci;
  if (isLua(ci)) {
    char buff[LUA_IDSIZE];
    int line = currentline(L, ci);
    luaO_chunkid(buff, getstr(getluaproto(ci)->source), LUA_IDSIZE);
    luaO_pushfstring(L, "%s:%d: %s", buff, line, msg);
  }
}

// OFFSET: 0x0043056A
// FUNCTION: fn_01433
void luaG_runerror(lua_State* L, const char* fmt, ...) {
  va_list argp;
  va_start(argp, fmt);
  addinfo(L, luaO_pushvfstring(L, fmt, argp));
  va_end(argp);
  luaG_errormsg(L);
}

// INLINED
static __forceinline int isinstack(CallInfo* ci, const TValue* o) {
  StkId p;
  for (p = ci->base; p < ci->top; p++) {
    if (o == p) {
      return 1;
    }
  }
  return 0;
}

// OFFSET: 0x004305F9
// FUNCTION: fn_01434
void luaG_typeerror(lua_State* L, const TValue* o, const char* op) {
  const char* name = NULL;
  const char* t = luaT_typenames[ttype(o)];
  const char* kind = (isinstack(L->ci, o)) ? getobjname(L, L->ci, cast_int(o - L->base), &name) : NULL;
  if (kind) {
    luaG_runerror(L, "attempt to %s %s '%s' (a %s value)", op, kind, name, t);
  } else {
    luaG_runerror(L, "attempt to %s a %s value", op, t);
  }
}

// OFFSET: 0x0043046B
// FUNCTION: fn_01430
void luaG_concaterror(lua_State* L, StkId p1, StkId p2) {
  if (ttisstring(p1) || ttisnumber(p1)) {
    p1 = p2;
  }
  luaG_typeerror(L, p1, "concatenate");
}

// OFFSET: 0x004303F4
// FUNCTION: fn_01427
void luaG_aritherror(lua_State* L, const TValue* p1, const TValue* p2) {
  TValue temp;
  if (luaV_tonumber(p1, &temp) == NULL) {
    p2 = p1;
  }
  luaG_typeerror(L, p2, "perform arithmetic on");
}

// OFFSET: 0x0043051C
// FUNCTION: fn_01432
int luaG_ordererror(lua_State* L, const TValue* p1, const TValue* p2) {
  const char* t1 = luaT_typenames[ttype(p1)];
  const char* t2 = luaT_typenames[ttype(p2)];
  if (t1[2] == t2[2]) {
    luaG_runerror(L, "attempt to compare two %s values", t1);
  } else {
    luaG_runerror(L, "attempt to compare %s with %s", t1, t2);
  }
  return 0;
}

// OFFSET: 0x0043073E
// FUNCTION: fn_01439
LUA_API const char* lua_getlocal(lua_State* L, const lua_Debug* ar, int n) {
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
static const char* getobjname(lua_State* L, CallInfo* ci, int reg, const char** name) {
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
    i = symbexec(p, pc, reg);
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










