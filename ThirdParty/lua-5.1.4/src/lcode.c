#include <math.h>
#include <stddef.h>

typedef unsigned int lu_int32;
typedef lu_int32 Instruction;
typedef unsigned char lu_byte;
typedef double lua_Number;

#define LUAI_MAXUPVALUES 60
#define LUAI_MAXVARS 200
#define NO_JUMP (-1)

#define SIZE_C 9
#define SIZE_B 9
#define SIZE_Bx (SIZE_C + SIZE_B)
#define SIZE_A 8
#define SIZE_OP 6

#define POS_OP 0
#define POS_A (POS_OP + SIZE_OP)
#define POS_C (POS_A + SIZE_A)
#define POS_B (POS_C + SIZE_C)
#define POS_Bx POS_C

#define MAXARG_Bx ((1 << SIZE_Bx) - 1)
#define MAXARG_sBx (MAXARG_Bx >> 1)

#define MASK1(n, p) ((~((~(Instruction)0) << (n))) << (p))
#define MASK0(n, p) (~MASK1(n, p))

#define GETARG_A(i) ((int)(((i) >> POS_A) & MASK1(SIZE_A, 0)))
#define SETARG_B(i, b) ((i) = (((i) & MASK0(SIZE_B, POS_B)) | ((((Instruction)(b)) << POS_B) & MASK1(SIZE_B, POS_B))))
#define GETARG_Bx(i) ((int)(((i) >> POS_Bx) & MASK1(SIZE_Bx, 0)))
#define GETARG_sBx(i) (GETARG_Bx(i) - MAXARG_sBx)

#define BITRK (1 << (SIZE_B - 1))
#define ISK(x) ((x) & BITRK)

#define luai_numadd(a, b) ((a) + (b))
#define luai_numsub(a, b) ((a) - (b))
#define luai_nummul(a, b) ((a) * (b))
#define luai_numdiv(a, b) ((a) / (b))
#define luai_nummod(a, b) ((a) - floor((a) / (b)) * (b))
#define luai_numpow(a, b) (pow(a, b))
#define luai_numunm(a) (-(a))
#define luai_numisnan(a) (!((a) == (a)))

typedef enum {
  OP_MOVE,
  OP_LOADK,
  OP_LOADBOOL,
  OP_LOADNIL,
  OP_GETUPVAL,
  OP_GETGLOBAL,
  OP_GETTABLE,
  OP_SETGLOBAL,
  OP_SETUPVAL,
  OP_SETTABLE,
  OP_NEWTABLE,
  OP_SELF,
  OP_ADD,
  OP_SUB,
  OP_MUL,
  OP_DIV,
  OP_MOD,
  OP_POW,
  OP_UNM,
  OP_NOT,
  OP_LEN,
  OP_CONCAT,
  OP_JMP,
  OP_EQ,
  OP_LT,
  OP_LE,
  OP_TEST,
  OP_TESTSET,
  OP_CALL,
  OP_TAILCALL,
  OP_RETURN,
  OP_FORLOOP,
  OP_FORPREP,
  OP_TFORLOOP,
  OP_SETLIST,
  OP_CLOSE,
  OP_CLOSURE,
  OP_VARARG
} OpCode;

typedef enum {
  VVOID,
  VNIL,
  VTRUE,
  VFALSE,
  VK,
  VKNUM,
  VLOCAL,
  VUPVAL,
  VGLOBAL,
  VINDEXED,
  VJMP,
  VRELOCABLE,
  VNONRELOC,
  VCALL,
  VVARARG
} expkind;

typedef struct expdesc {
  /* 0000 */ expkind k;
  /* 0008 */ union {
    struct {
      /* 0000 */ int info;
      /* 0004 */ int aux;
    } s;
    /* 0000 */ lua_Number nval;
  } u;
  /* 0010 */ int t;
  /* 0014 */ int f;
} expdesc;

typedef struct upvaldesc {
  /* 0000 */ lu_byte k;
  /* 0001 */ lu_byte info;
} upvaldesc;

struct GCObject;
struct TValue;
struct LocVar;
struct TString;
struct Table;
struct LexState;
struct lua_State;
struct BlockCnt;

typedef struct Proto {
  /* 0000 */ struct GCObject* next;
  /* 0004 */ lu_byte tt;
  /* 0005 */ lu_byte marked;
  /* 0008 */ struct TValue* k;
  /* 000C */ Instruction* code;
  /* 0010 */ struct Proto** p;
  /* 0014 */ int* lineinfo;
  /* 0018 */ struct LocVar* locvars;
  /* 001C */ struct TString** upvalues;
  /* 0020 */ struct TString* source;
  /* 0024 */ int sizeupvalues;
  /* 0028 */ int sizek;
  /* 002C */ int sizecode;
  /* 0030 */ int sizelineinfo;
  /* 0034 */ int sizep;
  /* 0038 */ int sizelocvars;
  /* 003C */ int linedefined;
  /* 0040 */ int lastlinedefined;
  /* 0044 */ struct GCObject* gclist;
  /* 0048 */ lu_byte nups;
  /* 0049 */ lu_byte numparams;
  /* 004A */ lu_byte is_vararg;
  /* 004B */ lu_byte maxstacksize;
} Proto;

typedef struct FuncState {
  /* 0000 */ Proto* f;
  /* 0004 */ struct Table* h;
  /* 0008 */ struct FuncState* prev;
  /* 000C */ struct LexState* ls;
  /* 0010 */ struct lua_State* L;
  /* 0014 */ struct BlockCnt* bl;
  /* 0018 */ int pc;
  /* 001C */ int lasttarget;
  /* 0020 */ int jpc;
  /* 0024 */ int freereg;
  /* 0028 */ int nk;
  /* 002C */ int np;
  /* 0030 */ short nlocvars;
  /* 0032 */ lu_byte nactvar;
  /* 0033 */ upvaldesc upvalues[LUAI_MAXUPVALUES];
  /* 00AC */ unsigned short actvar[LUAI_MAXVARS];
} FuncState;

#define getcode(fs, e) ((fs)->f->code[(e)->u.s.info])

// OFFSET: 0x00440B38
// FUNCTION: fn_01961
static int isnumeral(expdesc* e) {
  return (e->k == VKNUM && e->t == NO_JUMP && e->f == NO_JUMP);
}

// OFFSET: 0x00440709
// FUNCTION: fn_01951
int constfolding(OpCode op, expdesc* e1, expdesc* e2) {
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
void freeexp(FuncState* fs, expdesc* e) {
  if (e->k == VNONRELOC)
    freereg(fs, e->u.s.info);
}

// OFFSET: 0x00440AB0
// FUNCTION: fn_01958
int getjump(FuncState* fs, int pc) {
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
