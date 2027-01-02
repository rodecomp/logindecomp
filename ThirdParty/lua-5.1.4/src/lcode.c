#include <math.h>
#include <stdlib.h>
#include "llex.h"
#include "lopcodes.h"
#include "lparser.h"
#include "lstate.h"
#include "ltable.h"

#define NO_JUMP (-1)
#define getcode(fs, e) ((fs)->f->code[(e)->u.s.info])
#define hasjumps(e) ((e)->t != (e)->f)
#define SETARG(i, x, n, p) ((i) = ((i) & MASK0(n, p)) | ((cast(Instruction, x) << (p)) & MASK1(n, p)))
#define SETARG_A(i, x) SETARG(i, x, SIZE_A, POS_A)
#define SETARG_B(i, x) SETARG(i, x, SIZE_B, POS_B)
#define SETARG_C(i, x) SETARG(i, x, SIZE_C, POS_C)
#define SETARG_sBx(i, x) SETARG(i, (x) + MAXARG_sBx, SIZE_Bx, POS_Bx)
#define CREATE_ABC(op, a, b, c) (cast(Instruction, op) | (cast(Instruction, a) << POS_A) | (cast(Instruction, b) << POS_B) | (cast(Instruction, c) << POS_C))
#define CREATE_ABx(op, a, bx) (cast(Instruction, op) | (cast(Instruction, a) << POS_A) | (cast(Instruction, bx) << POS_Bx))
#define luaK_codeAsBx(fs, op, a, sbx) luaK_codeABx(fs, op, a, (sbx) + MAXARG_sBx)
#define testTMode(op) (luaP_opmodes[op] & (1 << 7))
#define luaM_growvector(L, v, n, size, t, limit, message) \
  if ((n) + 1 > (size)) \
    (v) = cast(t*, luaM_growaux_(L, v, &(size), sizeof(t), limit, message))
#define WHITEBITS 3
#define BLACKBIT 2
#define iswhite(o) ((o)->gch.marked & WHITEBITS)
#define isblack(o) ((o)->marked & (1 << BLACKBIT))
#define luaC_barrier(L, p, v) \
  if (iscollectable(v) && iswhite(gcvalue(v)) && isblack(p)) \
    luaC_barrierf(L, cast(GCObject*, p), gcvalue(v))

typedef enum BinOpr {
  OPR_ADD,
  OPR_SUB,
  OPR_MUL,
  OPR_DIV,
  OPR_MOD,
  OPR_POW,
  OPR_CONCAT,
  OPR_NE,
  OPR_EQ,
  OPR_LT,
  OPR_LE,
  OPR_GT,
  OPR_GE,
  OPR_AND,
  OPR_OR,
  OPR_NOBINOPR
} BinOpr;
typedef enum UnOpr { OPR_MINUS, OPR_NOT, OPR_LEN, OPR_NOUNOPR } UnOpr;

#define opmode(t, a, b, c, mode) (((t) << 7) | ((a) << 6) | ((b) << 4) | ((c) << 2) | (mode))

// GLOBAL: gl_00051
const lu_byte luaP_opmodes[NUM_OPCODES] = {
  opmode(0, 1, OpArgR, OpArgN, iABC),
  opmode(0, 1, OpArgK, OpArgN, iABx),
  opmode(0, 1, OpArgU, OpArgU, iABC),
  opmode(0, 1, OpArgR, OpArgN, iABC),
  opmode(0, 1, OpArgU, OpArgN, iABC),
  opmode(0, 1, OpArgK, OpArgN, iABx),
  opmode(0, 1, OpArgR, OpArgK, iABC),
  opmode(0, 0, OpArgK, OpArgN, iABx),
  opmode(0, 0, OpArgU, OpArgN, iABC),
  opmode(0, 0, OpArgK, OpArgK, iABC),
  opmode(0, 1, OpArgU, OpArgU, iABC),
  opmode(0, 1, OpArgR, OpArgK, iABC),
  opmode(0, 1, OpArgK, OpArgK, iABC),
  opmode(0, 1, OpArgK, OpArgK, iABC),
  opmode(0, 1, OpArgK, OpArgK, iABC),
  opmode(0, 1, OpArgK, OpArgK, iABC),
  opmode(0, 1, OpArgK, OpArgK, iABC),
  opmode(0, 1, OpArgK, OpArgK, iABC),
  opmode(0, 1, OpArgR, OpArgN, iABC),
  opmode(0, 1, OpArgR, OpArgN, iABC),
  opmode(0, 1, OpArgR, OpArgN, iABC),
  opmode(0, 1, OpArgR, OpArgR, iABC),
  opmode(0, 0, OpArgR, OpArgN, iAsBx),
  opmode(1, 0, OpArgK, OpArgK, iABC),
  opmode(1, 0, OpArgK, OpArgK, iABC),
  opmode(1, 0, OpArgK, OpArgK, iABC),
  opmode(1, 1, OpArgR, OpArgU, iABC),
  opmode(1, 1, OpArgR, OpArgU, iABC),
  opmode(0, 1, OpArgU, OpArgU, iABC),
  opmode(0, 1, OpArgU, OpArgU, iABC),
  opmode(0, 0, OpArgU, OpArgN, iABC),
  opmode(0, 1, OpArgR, OpArgN, iAsBx),
  opmode(0, 1, OpArgR, OpArgN, iAsBx),
  opmode(1, 0, OpArgN, OpArgU, iABC),
  opmode(0, 0, OpArgU, OpArgU, iABC),
  opmode(0, 0, OpArgN, OpArgN, iABC),
  opmode(0, 1, OpArgU, OpArgN, iABx),
  opmode(0, 1, OpArgU, OpArgN, iABC),
};

LUAI_FUNC TValue* luaH_set(lua_State* L, Table* table, const TValue* key);
LUAI_FUNC void* luaM_growaux_(lua_State* L, void* block, int* size, size_t elementSize, int limit, const char* message);
LUAI_FUNC void luaC_barrierf(lua_State* L, GCObject* object, GCObject* value);
LUAI_FUNC void luaX_syntaxerror(LexState* ls, const char* message);

#define luai_numadd(a, b) ((a) + (b))
#define luai_numsub(a, b) ((a) - (b))
#define luai_nummul(a, b) ((a) * (b))
#define luai_numdiv(a, b) ((a) / (b))
#define luai_nummod(a, b) ((a) - floor((a) / (b)) * (b))
#define luai_numpow(a, b) (pow(a, b))
#define luai_numunm(a) (-(a))
#define luai_numisnan(a) (!((a) == (a)))

// OFFSET: 0x00440B38
// FUNCTION: fn_01961
static int isnumeral(expdesc* e) {
  return (e->k == VKNUM && e->t == NO_JUMP && e->f == NO_JUMP);
}

// OFFSET: 0x00440709
// FUNCTION: fn_01951
static int constfolding(OpCode op, expdesc* e1, expdesc* e2) {
  lua_Number v1, v2, r;
  if (!isnumeral(e1) || !isnumeral(e2))
    return 0;
  v1 = e1->u.nval;
  v2 = e2->u.nval;
  switch (op) {
  case OP_ADD:
    r = luai_numadd(v1, v2);
    break;
  case OP_SUB:
    r = luai_numsub(v1, v2);
    break;
  case OP_MUL:
    r = luai_nummul(v1, v2);
    break;
  case OP_DIV:
    if (v2 == 0)
      return 0;
    r = luai_numdiv(v1, v2);
    break;
  case OP_MOD:
    if (v2 == 0)
      return 0;
    r = luai_nummod(v1, v2);
    break;
  case OP_POW:
    r = luai_numpow(v1, v2);
    break;
  case OP_UNM:
    r = luai_numunm(v1);
    break;
  case OP_LEN:
    return 0;
  default:
    r = 0;
    break;
  }
  if (luai_numisnan(r))
    return 0;
  e1->u.nval = r;
  return 1;
}

// OFFSET: 0x00440A93
// FUNCTION: fn_01957
static void freereg(FuncState* fs, int reg) {
  if (!ISK(reg) && reg >= fs->nactvar) {
    fs->freereg--;
  }
}

// OFFSET: 0x00440A79
// FUNCTION: fn_01956
static void freeexp(FuncState* fs, expdesc* e) {
  if (e->k == VNONRELOC)
    freereg(fs, e->u.s.info);
}

// OFFSET: 0x00440AB0
// FUNCTION: fn_01958
static int getjump(FuncState* fs, int pc) {
  int offset = GETARG_sBx(fs->f->code[pc]);
  if (offset == NO_JUMP)
    return NO_JUMP;
  else
    return (pc + 1) + offset;
}

// OFFSET: 0x00440F27
// FUNCTION: fn_01973
void luaK_fixline(FuncState* fs, int line) {
  fs->f->lineinfo[fs->pc - 1] = line;
}

// OFFSET: 0x00440F3E
// FUNCTION: fn_01974
int luaK_getlabel(FuncState* fs) {
  fs->lasttarget = fs->pc;
  return fs->pc;
}

// OFFSET: 0x004414F2
// FUNCTION: fn_01990
void luaK_setoneret(FuncState* fs, expdesc* e) {
  if (e->k == VCALL) {
    e->k = VNONRELOC;
    e->u.s.info = GETARG_A(getcode(fs, e));
  } else if (e->k == VVARARG) {
    SETARG_B(getcode(fs, e), 2);
    e->k = VRELOCABLE;
  }
}

// OFFSET: 0x00440A27
// FUNCTION: fn_01955
static void fixjump(FuncState* fs, int pc, int dest) {
  Instruction* jump = &fs->f->code[pc];
  int offset = dest - (pc + 1);
  if (abs(offset) > MAXARG_sBx)
    luaX_syntaxerror(fs->ls, "control structure too long");
  SETARG_sBx(*jump, offset);
}

// OFFSET: 0x00440AD9
// FUNCTION: fn_01959
static Instruction* getjumpcontrol(FuncState* fs, int pc) {
  Instruction* jump = &fs->f->code[pc];
  if (pc >= 1 && testTMode(GET_OPCODE(*(jump - 1))))
    return jump - 1;
  return jump;
}

// OFFSET: 0x004416FA
// FUNCTION: fn_01996
static int patchtestreg(FuncState* fs, int pc, int reg) {
  Instruction* i = getjumpcontrol(fs, pc);
  if (GET_OPCODE(*i) != OP_TESTSET)
    return 0;
  if (reg != NO_REG && reg != GETARG_B(*i))
    SETARG_A(*i, reg);
  else
    *i = CREATE_ABC(OP_TEST, GETARG_B(*i), 0, GETARG_C(*i));
  return 1;
}

// OFFSET: 0x004416B5
// FUNCTION: fn_01995
static void patchlistaux(FuncState* fs, int list, int target, int reg, int fallback) {
  while (list != NO_JUMP) {
    int next = getjump(fs, list);
    if (patchtestreg(fs, list, reg))
      fixjump(fs, list, target);
    else
      fixjump(fs, list, fallback);
    list = next;
  }
}

// OFFSET: 0x00441761
// FUNCTION: fn_01997
static void removevalues(FuncState* fs, int list) {
  for (; list != NO_JUMP; list = getjump(fs, list))
    patchtestreg(fs, list, NO_REG);
}

// OFFSET: 0x0044167C
// FUNCTION: fn_01994
static int need_value(FuncState* fs, int list) {
  for (; list != NO_JUMP; list = getjump(fs, list)) {
    Instruction* i = getjumpcontrol(fs, list);
    if (GET_OPCODE(*i) != OP_TESTSET)
      return 1;
  }
  return 0;
}

// OFFSET: 0x00440CFA
// FUNCTION: fn_01967
void luaK_concat(FuncState* fs, int* list, int tail) {
  if (tail == NO_JUMP)
    return;
  if (*list == NO_JUMP)
    *list = tail;
  else {
    int next, pc = *list;
    while ((next = getjump(fs, pc)) != NO_JUMP)
      pc = next;
    fixjump(fs, pc, tail);
  }
}

// OFFSET: 0x004411AC
// FUNCTION: fn_01983
void luaK_patchtohere(FuncState* fs, int list) {
  fs->lasttarget = fs->pc;
  luaK_concat(fs, &fs->jpc, list);
}

// OFFSET: 0x0044117C
// FUNCTION: fn_01982
void luaK_patchlist(FuncState* fs, int list, int target) {
  if (target == fs->pc)
    luaK_patchtohere(fs, list);
  else
    patchlistaux(fs, list, target, NO_REG, target);
}

// INLINED
static __forceinline void dischargejpc(FuncState* fs) {
  patchlistaux(fs, fs->jpc, fs->pc, NO_REG, fs->pc);
  fs->jpc = NO_JUMP;
}

// OFFSET: 0x00440C07
// FUNCTION: fn_01964
static int luaK_code(FuncState* fs, Instruction i, int line) {
  // GLOBAL: gl_00224
  static const char codeOverflow[] = "code size overflow";
  // GLOBAL: gl_00225
  static const char lineInfoOverflow[] = "code size overflow";
  Proto* f = fs->f;
  dischargejpc(fs);
  luaM_growvector(fs->L, f->code, fs->pc, f->sizecode, Instruction, MAX_INT, codeOverflow);
  f->code[fs->pc] = i;
  luaM_growvector(fs->L, f->lineinfo, fs->pc, f->sizelineinfo, int, MAX_INT, lineInfoOverflow);
  f->lineinfo[fs->pc] = line;
  return fs->pc++;
}

// OFFSET: 0x00440CA6
// FUNCTION: fn_01965
int luaK_codeABC(FuncState* fs, OpCode op, int a, int b, int c) {
  return luaK_code(fs, CREATE_ABC(op, a, b, c), fs->ls->lastline);
}

// OFFSET: 0x00440CD3
// FUNCTION: fn_01966
int luaK_codeABx(FuncState* fs, OpCode op, int a, unsigned int bx) {
  return luaK_code(fs, CREATE_ABx(op, a, bx), fs->ls->lastline);
}

// OFFSET: 0x00441091
// FUNCTION: fn_01979
int luaK_jump(FuncState* fs) {
  int pending = fs->jpc;
  int jump;
  fs->jpc = NO_JUMP;
  jump = luaK_codeAsBx(fs, OP_JMP, 0, NO_JUMP);
  luaK_concat(fs, &jump, pending);
  return jump;
}


// OFFSET: 0x0044141E
// FUNCTION: fn_01987
void luaK_ret(FuncState* fs, int first, int count) {
  luaK_codeABC(fs, OP_RETURN, first, count + 1, 0);
}

// OFFSET: 0x004410C7
// FUNCTION: fn_01980
void luaK_nil(FuncState* fs, int from, int n) {
  if (fs->pc > fs->lasttarget) {
    if (fs->pc == 0) {
      if (from >= fs->nactvar)
        return;
    } else {
      Instruction* prev = &fs->f->code[fs->pc - 1];
      if (GET_OPCODE(*prev) == OP_LOADNIL) {
        int start = GETARG_A(*prev), end = GETARG_B(*prev);
        if (start <= from && from <= end + 1) {
          if (from + n - 1 > end)
            SETARG_B(*prev, from + n - 1);
          return;
        }
      }
    }
  }
  luaK_codeABC(fs, OP_LOADNIL, from, from + n - 1, 0);
}

// OFFSET: 0x00440BCF
// FUNCTION: fn_01963
void luaK_checkstack(FuncState* fs, int n) {
  int top = fs->freereg + n;
  if (top > fs->f->maxstacksize) {
    if (top >= MAXSTACK)
      luaX_syntaxerror(fs->ls, "function or expression too complex");
    fs->f->maxstacksize = cast_byte(top);
  }
}

// OFFSET: 0x00441403
// FUNCTION: fn_01986
void luaK_reserveregs(FuncState* fs, int n) {
  luaK_checkstack(fs, n);
  fs->freereg += n;
}

// OFFSET: 0x00440474
// FUNCTION: fn_01946
static int addk(FuncState* fs, TValue* key, TValue* value) {
  lua_State* L = fs->L;
  TValue* index = luaH_set(L, fs->h, key);
  Proto* f = fs->f;
  int oldsize = f->sizek;
  if (ttisnumber(index))
    return cast_int(nvalue(index));
  setnvalue(index, cast_num(fs->nk));
  luaM_growvector(L, f->k, fs->nk, f->sizek, TValue, MAXARG_Bx, "constant table overflow");
  while (oldsize < f->sizek)
    setnilvalue(&f->k[oldsize++]);
  setobj(L, &f->k[fs->nk], value);
  luaC_barrier(L, f, value);
  return fs->nk++;
}

// OFFSET: 0x00441153
// FUNCTION: fn_01981
int luaK_numberK(FuncState* fs, lua_Number number) {
  TValue v;
  setnvalue(&v, number);
  return addk(fs, &v, &v);
}

// OFFSET: 0x00441657
// FUNCTION: fn_01993
int luaK_stringK(FuncState* fs, TString* str) {
  TValue v;
  v.value.gc = cast(GCObject*, str);
  v.tt = LUA_TSTRING;
  return addk(fs, &v, &v);
}

// INLINED
static __forceinline int nilK(FuncState* fs) {
  TValue key, v;
  setnilvalue(&v);
  sethvalue(fs->L, &key, fs->h);
  return addk(fs, &key, &v);
}

// INLINED
static __forceinline int boolK(FuncState* fs, int b) {
  TValue v;
  setbvalue(&v, b);
  return addk(fs, &v, &v);
}

// OFFSET: 0x00441546
// FUNCTION: fn_01991
void luaK_setreturns(FuncState* fs, expdesc* e, int nresults) {
  if (e->k == VCALL)
    SETARG_C(getcode(fs, e), nresults + 1);
  else if (e->k == VVARARG) {
    SETARG_B(getcode(fs, e), nresults + 1);
    SETARG_A(getcode(fs, e), fs->freereg);
    luaK_reserveregs(fs, 1);
  }
}

// OFFSET: 0x0044148F
// FUNCTION: fn_01989
void luaK_setlist(FuncState* fs, int base, int nelems, int tostore) {
  int c = (nelems - 1) / LFIELDS_PER_FLUSH + 1;
  int b = tostore == LUA_MULTRET ? 0 : tostore;
  if (c <= MAXARG_C)
    luaK_codeABC(fs, OP_SETLIST, base, b, c);
  else {
    luaK_codeABC(fs, OP_SETLIST, base, b, 0);
    luaK_code(fs, c, fs->ls->lastline);
  }
  fs->freereg = base + 1;
}

// OFFSET: 0x00440D39
// FUNCTION: fn_01968
void luaK_dischargevars(FuncState* fs, expdesc* e) {
  switch (e->k) {
  case VLOCAL:
    e->k = VNONRELOC;
    break;
  case VUPVAL:
    e->u.s.info = luaK_codeABC(fs, OP_GETUPVAL, 0, e->u.s.info, 0);
    e->k = VRELOCABLE;
    break;
  case VGLOBAL:
    e->u.s.info = luaK_codeABx(fs, OP_GETGLOBAL, 0, e->u.s.info);
    e->k = VRELOCABLE;
    break;
  case VINDEXED:
    freereg(fs, e->u.s.aux);
    freereg(fs, e->u.s.info);
    e->u.s.info = luaK_codeABC(fs, OP_GETTABLE, 0, e->u.s.info, e->u.s.aux);
    e->k = VRELOCABLE;
    break;
  case VCALL:
  case VVARARG:
    luaK_setoneret(fs, e);
    break;
  default:
    break;
  }
}

// OFFSET: 0x0044084C
// FUNCTION: fn_01953
static void discharge2reg(FuncState* fs, expdesc* e, int reg) {
  luaK_dischargevars(fs, e);
  switch (e->k) {
  case VNIL:
    luaK_nil(fs, reg, 1);
    break;
  case VTRUE:
  case VFALSE:
    luaK_codeABC(fs, OP_LOADBOOL, reg, e->k == VTRUE, 0);
    break;
  case VK:
    luaK_codeABx(fs, OP_LOADK, reg, e->u.s.info);
    break;
  case VKNUM:
    luaK_codeABx(fs, OP_LOADK, reg, luaK_numberK(fs, e->u.nval));
    break;
  case VRELOCABLE:
    SETARG_A(getcode(fs, e), reg);
    break;
  case VNONRELOC:
    if (reg != e->u.s.info)
      luaK_codeABC(fs, OP_MOVE, reg, e->u.s.info, 0);
    break;
  default:
    return;
  }
  e->u.s.info = reg;
  e->k = VNONRELOC;
}

// OFFSET: 0x00440821
// FUNCTION: fn_01952
static void discharge2anyreg(FuncState* fs, expdesc* e) {
  if (e->k != VNONRELOC) {
    luaK_reserveregs(fs, 1);
    discharge2reg(fs, e, fs->freereg - 1);
  }
}

// INLINED
static __forceinline int code_label(FuncState* fs, int reg, int value, int skip) {
  fs->lasttarget = fs->pc;
  return luaK_codeABC(fs, OP_LOADBOOL, reg, value, skip);
}

// OFFSET: 0x00440935
// FUNCTION: fn_01954
static void exp2reg(FuncState* fs, expdesc* e, int reg) {
  discharge2reg(fs, e, reg);
  if (e->k == VJMP)
    luaK_concat(fs, &e->t, e->u.s.info);
  if (hasjumps(e)) {
    int final;
    int falsepc = NO_JUMP, truepc = NO_JUMP;
    if (need_value(fs, e->t) || need_value(fs, e->f)) {
      int skip = e->k == VJMP ? NO_JUMP : luaK_jump(fs);
      falsepc = code_label(fs, reg, 0, 1);
      truepc = code_label(fs, reg, 1, 0);
      luaK_patchtohere(fs, skip);
    }
    fs->lasttarget = fs->pc;
    final = fs->pc;
    patchlistaux(fs, e->f, final, reg, falsepc);
    patchlistaux(fs, e->t, final, reg, truepc);
  }
  e->f = e->t = NO_JUMP;
  e->u.s.info = reg;
  e->k = VNONRELOC;
}

// OFFSET: 0x00440ED0
// FUNCTION: fn_01971
void luaK_exp2nextreg(FuncState* fs, expdesc* e) {
  luaK_dischargevars(fs, e);
  freeexp(fs, e);
  luaK_reserveregs(fs, 1);
  exp2reg(fs, e, fs->freereg - 1);
}

// OFFSET: 0x00440E87
// FUNCTION: fn_01970
int luaK_exp2anyreg(FuncState* fs, expdesc* e) {
  luaK_dischargevars(fs, e);
  if (e->k == VNONRELOC) {
    if (!hasjumps(e))
      return e->u.s.info;
    if (e->u.s.info >= fs->nactvar) {
      exp2reg(fs, e, e->u.s.info);
      return e->u.s.info;
    }
  }
  luaK_exp2nextreg(fs, e);
  return e->u.s.info;
}

// OFFSET: 0x00440F05
// FUNCTION: fn_01972
void luaK_exp2val(FuncState* fs, expdesc* e) {
  if (hasjumps(e))
    luaK_exp2anyreg(fs, e);
  else
    luaK_dischargevars(fs, e);
}

// OFFSET: 0x00440DD8
// FUNCTION: fn_01969
int luaK_exp2RK(FuncState* fs, expdesc* e) {
  luaK_exp2val(fs, e);
  switch (e->k) {
  case VNIL:
  case VTRUE:
  case VFALSE:
  case VKNUM:
    if (fs->nk <= MAXINDEXRK) {
      e->u.s.info = e->k == VNIL ? nilK(fs) : e->k == VKNUM ? luaK_numberK(fs, e->u.nval) : boolK(fs, e->k == VTRUE);
      e->k = VK;
      return RKASK(e->u.s.info);
    }
    break;
  case VK:
    if (e->u.s.info <= MAXINDEXRK)
      return RKASK(e->u.s.info);
    break;
  default:
    break;
  }
  return luaK_exp2anyreg(fs, e);
}

// OFFSET: 0x004415C1
// FUNCTION: fn_01992
void luaK_storevar(FuncState* fs, expdesc* var, expdesc* e) {
  switch (var->k) {
  case VLOCAL:
    freeexp(fs, e);
    exp2reg(fs, e, var->u.s.info);
    return;
  case VUPVAL: {
    int reg = luaK_exp2anyreg(fs, e);
    luaK_codeABC(fs, OP_SETUPVAL, reg, var->u.s.info, 0);
    break;
  }
  case VGLOBAL: {
    int reg = luaK_exp2anyreg(fs, e);
    luaK_codeABx(fs, OP_SETGLOBAL, reg, var->u.s.info);
    break;
  }
  case VINDEXED: {
    int value = luaK_exp2RK(fs, e);
    luaK_codeABC(fs, OP_SETTABLE, var->u.s.info, var->u.s.aux, value);
    break;
  }
  default:
    break;
  }
  freeexp(fs, e);
}

// OFFSET: 0x0044143A
// FUNCTION: fn_01988
void luaK_self(FuncState* fs, expdesc* e, expdesc* key) {
  int base;
  luaK_exp2anyreg(fs, e);
  freeexp(fs, e);
  base = fs->freereg;
  luaK_reserveregs(fs, 2);
  luaK_codeABC(fs, OP_SELF, base, e->u.s.info, luaK_exp2RK(fs, key));
  freeexp(fs, key);
  e->u.s.info = base;
  e->k = VNONRELOC;
}

// OFFSET: 0x00441010
// FUNCTION: fn_01977
void luaK_indexed(FuncState* fs, expdesc* table, expdesc* key) {
  table->u.s.aux = luaK_exp2RK(fs, key);
  table->k = VINDEXED;
}

// OFFSET: 0x00440B05
// FUNCTION: fn_01960
static void invertjump(FuncState* fs, expdesc* e) {
  Instruction* i = getjumpcontrol(fs, e->u.s.info);
  SETARG_A(*i, !GETARG_A(*i));
}

// OFFSET: 0x00440B58
// FUNCTION: fn_01962
static int jumponcond(FuncState* fs, expdesc* e, int cond) {
  if (e->k == VRELOCABLE) {
    Instruction i = getcode(fs, e);
    if (GET_OPCODE(i) == OP_NOT) {
      fs->pc--;
      luaK_codeABC(fs, OP_TEST, GETARG_B(i), 0, !cond);
      return luaK_jump(fs);
    }
  }
  discharge2anyreg(fs, e);
  freeexp(fs, e);
  luaK_codeABC(fs, OP_TESTSET, NO_REG, e->u.s.info, cond);
  return luaK_jump(fs);
}

// OFFSET: 0x00440FAA
// FUNCTION: fn_01976
void luaK_goiftrue(FuncState* fs, expdesc* e) {
  int pc;
  luaK_dischargevars(fs, e);
  switch (e->k) {
  case VTRUE:
  case VK:
  case VKNUM:
    pc = NO_JUMP;
    break;
  case VJMP:
    invertjump(fs, e);
    pc = e->u.s.info;
    break;
  default:
    pc = jumponcond(fs, e, 0);
    break;
  }
  luaK_concat(fs, &e->f, pc);
  luaK_patchtohere(fs, e->t);
  e->t = NO_JUMP;
}

// OFFSET: 0x00440F4C
// FUNCTION: fn_01975
static void luaK_goiffalse(FuncState* fs, expdesc* e) {
  int pc;
  luaK_dischargevars(fs, e);
  switch (e->k) {
  case VNIL:
  case VFALSE:
    pc = NO_JUMP;
    break;
  case VJMP:
    pc = e->u.s.info;
    break;
  default:
    pc = jumponcond(fs, e, 1);
    break;
  }
  luaK_concat(fs, &e->t, pc);
  luaK_patchtohere(fs, e->f);
  e->f = NO_JUMP;
}

// OFFSET: 0x004406E5
// FUNCTION: fn_01950
static int condjump(FuncState* fs, OpCode op, int A, int B, int C) {
  luaK_codeABC(fs, op, A, B, C);
  return luaK_jump(fs);
}

// OFFSET: 0x004405DE
// FUNCTION: fn_01948
static void codecomp(FuncState* fs, OpCode op, int cond, expdesc* e1, expdesc* e2) {
  int e1rk = luaK_exp2RK(fs, e1);
  int e2rk = luaK_exp2RK(fs, e2);
  freeexp(fs, e2);
  freeexp(fs, e1);
  if (cond == 0 && op != OP_EQ) {
    int temp = e1rk;
    e1rk = e2rk;
    e2rk = temp;
    cond = 1;
  }
  e1->u.s.info = condjump(fs, op, cond, e1rk, e2rk);
  e1->k = VJMP;
}

// OFFSET: 0x00440642
// FUNCTION: fn_01949
static void codenot(FuncState* fs, expdesc* e) {
  int temp;
  luaK_dischargevars(fs, e);
  switch (e->k) {
  case VNIL:
  case VFALSE:
    e->k = VTRUE;
    break;
  case VK:
  case VKNUM:
  case VTRUE:
    e->k = VFALSE;
    break;
  case VJMP:
    invertjump(fs, e);
    break;
  case VRELOCABLE:
  case VNONRELOC:
    discharge2anyreg(fs, e);
    freeexp(fs, e);
    e->u.s.info = luaK_codeABC(fs, OP_NOT, 0, e->u.s.info, 0);
    e->k = VRELOCABLE;
    break;
  default:
    break;
  }
  temp = e->f;
  e->f = e->t;
  e->t = temp;
  removevalues(fs, e->f);
  removevalues(fs, e->t);
}

// OFFSET: 0x0044054C
// FUNCTION: fn_01947
static void codearith(FuncState* fs, OpCode op, expdesc* e1, expdesc* e2) {
  if (!constfolding(op, e1, e2)) {
    int right = op == OP_UNM || op == OP_LEN ? 0 : luaK_exp2RK(fs, e2);
    int left = luaK_exp2RK(fs, e1);
    if (left > right) {
      freeexp(fs, e1);
      freeexp(fs, e2);
    } else {
      freeexp(fs, e2);
      freeexp(fs, e1);
    }
    e1->u.s.info = luaK_codeABC(fs, op, 0, left, right);
    e1->k = VRELOCABLE;
  }
}


// OFFSET: 0x00441372
// FUNCTION: fn_01985
void luaK_prefix(FuncState* fs, UnOpr op, expdesc* e) {
  expdesc zero;
  zero.k = VKNUM;
  zero.u.nval = 0;
  zero.t = zero.f = NO_JUMP;
  switch (op) {
  case OPR_MINUS:
    if (!isnumeral(e))
      luaK_exp2anyreg(fs, e);
    codearith(fs, OP_UNM, e, &zero);
    break;
  case OPR_NOT:
    codenot(fs, e);
    break;
  case OPR_LEN:
    luaK_exp2anyreg(fs, e);
    codearith(fs, OP_LEN, e, &zero);
    break;
  default:
    break;
  }
}

// OFFSET: 0x0044102E
// FUNCTION: fn_01978
void luaK_infix(FuncState* fs, BinOpr op, expdesc* e) {
  switch (op) {
  case OPR_AND:
    luaK_goiftrue(fs, e);
    break;
  case OPR_OR:
    luaK_goiffalse(fs, e);
    break;
  case OPR_CONCAT:
    luaK_exp2nextreg(fs, e);
    break;
  case OPR_ADD:
  case OPR_SUB:
  case OPR_MUL:
  case OPR_DIV:
  case OPR_MOD:
  case OPR_POW:
    if (!isnumeral(e))
      luaK_exp2RK(fs, e);
    break;
  default:
    luaK_exp2RK(fs, e);
    break;
  }
}

// OFFSET: 0x004411CA
// FUNCTION: fn_01984
void luaK_posfix(FuncState* fs, BinOpr op, expdesc* e1, expdesc* e2) {
  switch (op) {
  case OPR_AND:
    luaK_dischargevars(fs, e2);
    luaK_concat(fs, &e2->f, e1->f);
    *e1 = *e2;
    break;
  case OPR_OR:
    luaK_dischargevars(fs, e2);
    luaK_concat(fs, &e2->t, e1->t);
    *e1 = *e2;
    break;
  case OPR_CONCAT:
    luaK_exp2val(fs, e2);
    if (e2->k == VRELOCABLE && GET_OPCODE(getcode(fs, e2)) == OP_CONCAT) {
      freeexp(fs, e1);
      SETARG_B(getcode(fs, e2), e1->u.s.info);
      e1->k = VRELOCABLE;
      e1->u.s.info = e2->u.s.info;
    } else {
      luaK_exp2nextreg(fs, e2);
      codearith(fs, OP_CONCAT, e1, e2);
    }
    break;
  case OPR_ADD:
    codearith(fs, OP_ADD, e1, e2);
    break;
  case OPR_SUB:
    codearith(fs, OP_SUB, e1, e2);
    break;
  case OPR_MUL:
    codearith(fs, OP_MUL, e1, e2);
    break;
  case OPR_DIV:
    codearith(fs, OP_DIV, e1, e2);
    break;
  case OPR_MOD:
    codearith(fs, OP_MOD, e1, e2);
    break;
  case OPR_POW:
    codearith(fs, OP_POW, e1, e2);
    break;
  case OPR_EQ:
    codecomp(fs, OP_EQ, 1, e1, e2);
    break;
  case OPR_NE:
    codecomp(fs, OP_EQ, 0, e1, e2);
    break;
  case OPR_LT:
    codecomp(fs, OP_LT, 1, e1, e2);
    break;
  case OPR_LE:
    codecomp(fs, OP_LE, 1, e1, e2);
    break;
  case OPR_GT:
    codecomp(fs, OP_LT, 0, e1, e2);
    break;
  case OPR_GE:
    codecomp(fs, OP_LE, 0, e1, e2);
    break;
  default:
    break;
  }
}
