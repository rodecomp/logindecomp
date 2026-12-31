#pragma once

#include "llimits.h"

enum OpMode { iABC, iABx, iAsBx };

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

#define MAXARG_A ((1 << SIZE_A) - 1)
#define MAXARG_B ((1 << SIZE_B) - 1)
#define MAXARG_C ((1 << SIZE_C) - 1)

#define MASK1(n, p) ((~((~(Instruction)0) << n)) << p)
#define MASK0(n, p) (~MASK1(n, p))

#define GET_OPCODE(i) (cast(OpCode, ((i) >> POS_OP) & MASK1(SIZE_OP, 0)))
#define GETARG_A(i) (cast(int, ((i) >> POS_A) & MASK1(SIZE_A, 0)))
#define GETARG_B(i) (cast(int, ((i) >> POS_B) & MASK1(SIZE_B, 0)))
#define GETARG_C(i) (cast(int, ((i) >> POS_C) & MASK1(SIZE_C, 0)))
#define GETARG_Bx(i) (cast(int, ((i) >> POS_Bx) & MASK1(SIZE_Bx, 0)))
#define GETARG_sBx(i) (GETARG_Bx(i) - MAXARG_sBx)

#define BITRK (1 << (SIZE_B - 1))
#define ISK(x) ((x) & BITRK)
#define INDEXK(r) ((int)(r) & ~BITRK)
#define MAXINDEXRK (BITRK - 1)
#define RKASK(x) ((x) | BITRK)

#define NO_REG MAXARG_A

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

#define NUM_OPCODES (cast(int, OP_VARARG) + 1)

enum OpArgMask {
  OpArgN,
  OpArgU,
  OpArgR,
  OpArgK
};

extern const lu_byte luaP_opmodes[NUM_OPCODES];

#define getOpMode(m) (cast(enum OpMode, luaP_opmodes[m] & 3))
#define getBMode(m) (cast(enum OpArgMask, (luaP_opmodes[m] >> 4) & 3))
#define getCMode(m) (cast(enum OpArgMask, (luaP_opmodes[m] >> 2) & 3))
#define testAMode(m) (luaP_opmodes[m] & (1 << 6))

#define LFIELDS_PER_FLUSH 50
