#include <stddef.h>
#include "lua.h"
#include "llex.h"
#include "lobject.h"
#include "lparser.h"
#include "lstate.h"

#define NO_JUMP (-1)

#define getlocvar(fs, i) ((fs)->f->locvars[(fs)->actvar[i]])

typedef struct BlockCnt {
  /* 0000 */ struct BlockCnt* previous;
  /* 0004 */ int breaklist;
  /* 0008 */ lu_byte nactvar;
  /* 0009 */ lu_byte upval;
  /* 000A */ lu_byte isbreakable;
} BlockCnt;

// OFFSET: 0x0043DE1E
// FUNCTION: fn_01878
void adjustlocalvars(LexState* ls, int nvars) {
  FuncState* fs = ls->fs;
  fs->nactvar = cast_byte(fs->nactvar + nvars);
  for (; nvars; nvars--) {
    getlocvar(fs, fs->nactvar - nvars).startpc = fs->pc;
  }
}

// OFFSET: 0x0043DFA6
// FUNCTION: fn_01881
int block_follow(int token) {
  switch (token) {
    case TK_ELSE:
    case TK_ELSEIF:
    case TK_END:
    case TK_UNTIL:
    case TK_EOS:
      return 1;
    default:
      return 0;
  }
}

// OFFSET: 0x0043E63D
// FUNCTION: fn_01894
void enterblock(FuncState* fs, BlockCnt* bl, lu_byte isbreakable) {
  bl->breaklist = NO_JUMP;
  bl->isbreakable = isbreakable;
  bl->nactvar = fs->nactvar;
  bl->upval = 0;
  bl->previous = fs->bl;
  fs->bl = bl;
  lua_assert(fs->freereg == fs->nactvar);
}

typedef enum {
  OPR_ADD, OPR_SUB, OPR_MUL, OPR_DIV, OPR_MOD, OPR_POW,
  OPR_CONCAT, OPR_NE, OPR_EQ, OPR_LT, OPR_LE, OPR_GT, OPR_GE,
  OPR_AND, OPR_OR, OPR_NOBINOPR
} BinOpr;

// OFFSET: 0x0043ED3E
// FUNCTION: fn_01908
BinOpr getbinopr(int op) {
  switch (op) {
    case '+': return OPR_ADD;
    case '-': return OPR_SUB;
    case '*': return OPR_MUL;
    case '/': return OPR_DIV;
    case '%': return OPR_MOD;
    case '^': return OPR_POW;
    case TK_CONCAT: return OPR_CONCAT;
    case TK_NE: return OPR_NE;
    case TK_EQ: return OPR_EQ;
    case '<': return OPR_LT;
    case TK_LE: return OPR_LE;
    case '>': return OPR_GT;
    case TK_GE: return OPR_GE;
    case TK_AND: return OPR_AND;
    case TK_OR: return OPR_OR;
    default: return OPR_NOBINOPR;
  }
}

// OFFSET: 0x0043F707
// FUNCTION: fn_01923
void removevars(LexState* ls, int tolevel) {
  FuncState* fs = ls->fs;
  while (fs->nactvar > tolevel) {
    fs->nactvar--;
    getlocvar(fs, fs->nactvar).endpc = fs->pc;
  }
}
