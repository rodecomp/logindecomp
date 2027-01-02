#include <stddef.h>
#include <string.h>
#include "lua.h"
#include "llex.h"
#include "lobject.h"
#include "lopcodes.h"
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
static int block_follow(int token) {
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
static BinOpr getbinopr(int op) {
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

typedef enum { OPR_MINUS, OPR_NOT, OPR_LEN, OPR_NOUNOPR } UnOpr;

typedef struct LHS_assign {
  /* 0000 */ struct LHS_assign* prev;
  /* 0008 */ expdesc v;
} LHS_assign;

typedef struct ConsControl {
  /* 0000 */ expdesc v;
  /* 0018 */ expdesc* t;
  /* 001C */ int nh;
  /* 0020 */ int na;
  /* 0024 */ int tostore;
} ConsControl;

// GLOBAL: gl_00184
static char parser_empty_string;

// GLOBAL: gl_00133
const struct {
  /* 0000 */ lu_byte left;
  /* 0001 */ lu_byte right;
} priority[] = {
  {6, 6}, {6, 6}, {7, 7}, {7, 7}, {7, 7}, {10, 9}, {5, 4},
  {3, 3}, {3, 3}, {3, 3}, {3, 3}, {3, 3}, {3, 3}, {2, 2}, {1, 1}
};

LUAI_FUNC void luaX_next(LexState*);
LUAI_FUNC void luaX_lookahead(LexState*);
LUAI_FUNC void luaX_setinput(lua_State*, LexState*, ZIO*, TString*);
LUAI_FUNC void luaX_syntaxerror(LexState*, const char*);
LUAI_FUNC void luaX_lexerror(LexState*, const char*, int);
LUAI_FUNC const char* luaX_token2str(LexState*, int);
LUAI_FUNC TString* luaX_newstring(LexState*, const char*, size_t);
LUAI_FUNC int luaO_int2fb(unsigned int);
LUAI_FUNC void* luaM_growaux_(lua_State*, void*, int*, size_t, int, const char*);
LUAI_FUNC void* luaM_realloc_(lua_State*, void*, size_t, size_t);
LUAI_FUNC void* luaM_toobig(lua_State*);
LUAI_FUNC void luaC_barrierf(lua_State*, GCObject*, GCObject*);
LUAI_FUNC void luaD_growstack(lua_State*, int);
LUAI_FUNC Table* luaH_new(lua_State*, int, int);
LUAI_FUNC Proto* luaF_newproto(lua_State*);
LUAI_FUNC TString* luaS_newlstr(lua_State*, const char*, size_t);
LUAI_FUNC int luaK_codeABC(FuncState*, OpCode, int, int, int);
LUAI_FUNC int luaK_codeABx(FuncState*, OpCode, int, unsigned int);
LUAI_FUNC void luaK_concat(FuncState*, int*, int);
LUAI_FUNC void luaK_dischargevars(FuncState*, expdesc*);
LUAI_FUNC int luaK_exp2RK(FuncState*, expdesc*);
LUAI_FUNC int luaK_exp2anyreg(FuncState*, expdesc*);
LUAI_FUNC void luaK_exp2nextreg(FuncState*, expdesc*);
LUAI_FUNC void luaK_exp2val(FuncState*, expdesc*);
LUAI_FUNC void luaK_fixline(FuncState*, int);
LUAI_FUNC int luaK_getlabel(FuncState*);
LUAI_FUNC void luaK_goiftrue(FuncState*, expdesc*);
LUAI_FUNC void luaK_indexed(FuncState*, expdesc*, expdesc*);
LUAI_FUNC void luaK_infix(FuncState*, BinOpr, expdesc*);
LUAI_FUNC int luaK_jump(FuncState*);
LUAI_FUNC void luaK_nil(FuncState*, int, int);
LUAI_FUNC int luaK_numberK(FuncState*, lua_Number);
LUAI_FUNC void luaK_patchlist(FuncState*, int, int);
LUAI_FUNC void luaK_patchtohere(FuncState*, int);
LUAI_FUNC void luaK_posfix(FuncState*, BinOpr, expdesc*, expdesc*);
LUAI_FUNC void luaK_prefix(FuncState*, UnOpr, expdesc*);
LUAI_FUNC void luaK_reserveregs(FuncState*, int);
LUAI_FUNC void luaK_ret(FuncState*, int, int);
LUAI_FUNC void luaK_self(FuncState*, expdesc*, expdesc*);
LUAI_FUNC void luaK_setlist(FuncState*, int, int, int);
LUAI_FUNC void luaK_setoneret(FuncState*, expdesc*);
LUAI_FUNC void luaK_setreturns(FuncState*, expdesc*, int);
LUAI_FUNC void luaK_storevar(FuncState*, expdesc*, expdesc*);
LUAI_FUNC int luaK_stringK(FuncState*, TString*);
LUAI_FUNC void luaK_checkstack(FuncState*, int);

void chunk(LexState*);
int statement(LexState*);
BinOpr subexpr(LexState*, expdesc*, unsigned int);
void primaryexp(LexState*, expdesc*);

#define hasmultret(k) ((k) == VCALL || (k) == VVARARG)
#define getcode(fs, e) ((fs)->f->code[(e)->u.s.info])
#define SETARG_B(i, b) ((i) = ((i) & MASK0(SIZE_B, POS_B)) | ((cast(Instruction, b) << POS_B) & MASK1(SIZE_B, POS_B)))
#define SETARG_C(i, c) ((i) = ((i) & MASK0(SIZE_C, POS_C)) | ((cast(Instruction, c) << POS_C) & MASK1(SIZE_C, POS_C)))
#define SET_OPCODE(i, op) ((i) = ((i) & MASK0(SIZE_OP, POS_OP)) | cast(Instruction, op))
#define expr(ls, v) subexpr(ls, v, 0)
#define checklimit(fs, v, l, m) if ((v) > (l)) errorlimit(fs, l, m)
#define new_localvarliteral(ls, s, n) new_localvar(ls, luaX_newstring(ls, s, sizeof(s) - 1), n)
#define luaM_growvector(L, v, n, size, type, limit, msg) \
  if ((n) + 1 > (size)) (v) = cast(type*, luaM_growaux_(L, v, &(size), sizeof(type), limit, msg))
#define luaM_reallocvector(L, v, old, n, type) \
  ((v) = cast(type*, cast(size_t, (n) + 1) <= MAX_SIZET / sizeof(type) ? luaM_realloc_(L, v, (old) * sizeof(type), (n) * sizeof(type)) : luaM_toobig(L)))
#define WHITE0BIT 0
#define WHITE1BIT 1
#define BLACKBIT 2
#define bitmask(b) (1 << (b))
#define bit2mask(b1, b2) (bitmask(b1) | bitmask(b2))
#define testbits(x, m) ((x) & (m))
#define testbit(x, b) testbits(x, bitmask(b))
#define test2bits(x, b1, b2) testbits(x, (bit2mask(b1, b2)))
#define iswhite(x) test2bits((x)->gch.marked, WHITE0BIT, WHITE1BIT)
#define isblack(x) testbit((x)->gch.marked, BLACKBIT)

#define obj2gco(v) cast(GCObject*, v)
#define luaC_objbarrier(L, p, o) \
  do { \
    if (iswhite(obj2gco(o)) && isblack(obj2gco(p))) luaC_barrierf(L, obj2gco(p), obj2gco(o)); \
  } while (0)

#define setptvalue(L, obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.gc = cast(GCObject*, (x)); \
    i_o->tt = LUA_TPROTO; \
  }

#define incr_top(L) \
  do { \
    if (cast(char*, (L)->stack_last) - cast(char*, (L)->top) <= cast(int, sizeof(TValue))) luaD_growstack(L, 1); \
    (L)->top++; \
  } while (0)

// INLINED
static __inline void init_exp(expdesc* e, expkind k, int info) {
  e->f = e->t = NO_JUMP;
  e->k = k;
  e->u.s.info = info;
}

// OFFSET: 0x0043E114
// FUNCTION: fn_01885
void check_conflict(LexState* ls, LHS_assign* lh, expdesc* v) {
  FuncState* fs = ls->fs;
  int extra = fs->freereg;
  int conflict = 0;
  for (; lh; lh = lh->prev) {
    if (lh->v.k == VINDEXED) {
      if (lh->v.u.s.info == v->u.s.info) {
        lh->v.u.s.info = extra;
        conflict = 1;
      }
      if (lh->v.u.s.aux == v->u.s.info) {
        lh->v.u.s.aux = extra;
        conflict = 1;
      }
    }
  }
  if (conflict) {
    luaK_codeABC(fs, OP_MOVE, fs->freereg, v->u.s.info, 0);
    luaK_reserveregs(fs, 1);
  }
}

// OFFSET: 0x0043E3F3
// FUNCTION: fn_01891
void codestring(LexState* ls, expdesc* e, TString* s) {
  init_exp(e, VK, luaK_stringK(ls->fs, s));
}

// OFFSET: 0x0043EF95
// FUNCTION: fn_01911
void leaveblock(FuncState* fs) {
  BlockCnt* bl = fs->bl;
  fs->bl = bl->previous;
  removevars(fs->ls, bl->nactvar);
  if (bl->upval) luaK_codeABC(fs, OP_CLOSE, bl->nactvar, 0, 0);
  fs->freereg = fs->nactvar;
  luaK_patchtohere(fs, bl->breaklist);
}

// OFFSET: 0x0043FD1A
// FUNCTION: fn_01933
int testnext(LexState* ls, int token) {
  if (ls->t.token == token) {
    luaX_next(ls);
    return 1;
  }
  return 0;
}

// OFFSET: 0x0043E68E
// FUNCTION: fn_01896
void error_expected(LexState* ls, int token) {
  luaX_syntaxerror(ls, luaO_pushfstring(ls->L, "'%s' expected", luaX_token2str(ls, token)));
}

// OFFSET: 0x0043E0FB
// FUNCTION: fn_01884
void check(LexState* ls, int token) {
  if (ls->t.token != token) error_expected(ls, token);
}

// OFFSET: 0x0043E1F3
// FUNCTION: fn_01888
void checknext(LexState* ls, int token) {
  check(ls, token);
  luaX_next(ls);
}

// OFFSET: 0x0043FBD4
// FUNCTION: fn_01930
TString* str_checkname(LexState* ls) {
  TString* name;
  if (ls->t.token != TK_NAME) error_expected(ls, TK_NAME);
  name = ls->t.seminfo.ts;
  luaX_next(ls);
  return name;
}

// OFFSET: 0x0043E1D7
// FUNCTION: fn_01887
void checkname(LexState* ls, expdesc* e) {
  codestring(ls, e, str_checkname(ls));
}

// OFFSET: 0x0043E179
// FUNCTION: fn_01886
void check_match(LexState* ls, int what, int who, int where) {
  if (!testnext(ls, what)) {
    if (where == ls->linenumber) error_expected(ls, what);
    else luaX_syntaxerror(ls, luaO_pushfstring(ls->L, "'%s' expected (to close '%s' at line %d)",
                                              luaX_token2str(ls, what), luaX_token2str(ls, who), where));
  }
}

// OFFSET: 0x0043E664
// FUNCTION: fn_01895
void enterlevel(LexState* ls) {
  if (++ls->L->nCcalls > LUAI_MAXCCALLS) luaX_lexerror(ls, "chunk has too many syntax levels", 0);
}

// OFFSET: 0x0043E6B9
// FUNCTION: fn_01897
void errorlimit(FuncState* fs, int limit, const char* what) {
  const char* msg;
  int line = fs->f->linedefined;
  if (line == 0) msg = luaO_pushfstring(fs->L, "main function has more than %d %s", limit, what);
  else msg = luaO_pushfstring(fs->L, "function at line %d has more than %d %s", line, limit, what);
  luaX_lexerror(fs->ls, msg, 0);
}

// OFFSET: 0x0043DDAB
// FUNCTION: fn_01877
void adjust_assign(LexState* ls, int nvars, int nexps, expdesc* e) {
  FuncState* fs = ls->fs;
  int extra = nvars - nexps;
  if (hasmultret(e->k)) {
    extra++;
    if (extra < 0) extra = 0;
    luaK_setreturns(fs, e, extra);
    if (extra > 1) luaK_reserveregs(fs, extra - 1);
  } else {
    if (e->k != VVOID) luaK_exp2nextreg(fs, e);
    if (extra > 0) {
      int reg = fs->freereg;
      luaK_reserveregs(fs, extra);
      luaK_nil(fs, reg, extra);
    }
  }
}

// OFFSET: 0x0043DF79
// FUNCTION: fn_01880
void block(LexState* ls) {
  FuncState* fs = ls->fs;
  BlockCnt bl;
  enterblock(fs, &bl, 0);
  chunk(ls);
  leaveblock(fs);
}

// OFFSET: 0x0043E092
// FUNCTION: fn_01883
void breakstat(LexState* ls) {
  FuncState* fs = ls->fs;
  BlockCnt* bl = fs->bl;
  int upval = 0;
  while (bl && !bl->isbreakable) {
    upval |= bl->upval;
    bl = bl->previous;
  }
  if (!bl) luaX_syntaxerror(ls, "no loop to break");
  if (upval) luaK_codeABC(fs, OP_CLOSE, bl->nactvar, 0, 0);
  luaK_concat(fs, &bl->breaklist, luaK_jump(fs));
}

// OFFSET: 0x0043E20E
// FUNCTION: fn_01889
void chunk(LexState* ls) {
  int last = 0;
  enterlevel(ls);
  while (!last && !block_follow(ls->t.token)) {
    FuncState* fs;
    last = statement(ls);
    testnext(ls, ';');
    fs = ls->fs;
    fs->freereg = fs->nactvar;
  }
  ls->L->nCcalls--;
}

// OFFSET: 0x0043F670
// FUNCTION: fn_01922
int registerlocalvar(LexState* ls, TString* name) {
  FuncState* fs = ls->fs;
  Proto* f = fs->f;
  int i = f->sizelocvars;
  luaM_growvector(ls->L, f->locvars, fs->nlocvars, f->sizelocvars, LocVar, SHRT_MAX, "too many local variables");
  while (i < f->sizelocvars) f->locvars[i++].varname = NULL;
  f->locvars[fs->nlocvars].varname = name;
  luaC_objbarrier(ls->L, f, name);
  return fs->nlocvars++;
}

// OFFSET: 0x0043F1F6
// FUNCTION: fn_01916
void new_localvar(LexState* ls, TString* name, int n) {
  FuncState* fs = ls->fs;
  checklimit(fs, fs->nactvar + n + 1, LUAI_MAXVARS, "local variables");
  fs->actvar[fs->nactvar + n] = cast(unsigned short, registerlocalvar(ls, name));
}

// OFFSET: 0x0043EE81
// FUNCTION: fn_01910
int indexupvalue(FuncState* fs, TString* name, expdesc* v) {
  Proto* f = fs->f;
  int oldsize = f->sizeupvalues;
  int i;
  for (i = 0; i < f->nups; i++) {
    if (fs->upvalues[i].k == v->k && fs->upvalues[i].info == v->u.s.info) return i;
  }
  checklimit(fs, f->nups + 1u, LUAI_MAXUPVALUES, "upvalues");
  luaM_growvector(fs->L, f->upvalues, f->nups, f->sizeupvalues, TString*, MAX_INT, &parser_empty_string);
  while (oldsize < f->sizeupvalues) f->upvalues[oldsize++] = NULL;
  f->upvalues[f->nups] = name;
  luaC_objbarrier(fs->L, f, name);
  fs->upvalues[f->nups].k = cast_byte(v->k);
  fs->upvalues[f->nups].info = cast_byte(v->u.s.info);
  return f->nups++;
}

// INLINED
static __inline int searchvar(FuncState* fs, TString* name) {
  int i;
  for (i = fs->nactvar - 1; i >= 0; i--) {
    if (name == getlocvar(fs, i).varname) return i;
  }
  return -1;
}

// INLINED
static __inline void markupval(FuncState* fs, int level) {
  BlockCnt* bl = fs->bl;
  while (bl && bl->nactvar > level) bl = bl->previous;
  if (bl) bl->upval = 1;
}

// OFFSET: 0x0043F9FE
// FUNCTION: fn_01928
expkind singlevaraux(FuncState* fs, TString* name, expdesc* v, int base) {
  int reg;
  if (!fs) {
    init_exp(v, VGLOBAL, NO_REG);
    return VGLOBAL;
  }
  reg = searchvar(fs, name);
  if (reg >= 0) {
    init_exp(v, VLOCAL, reg);
    if (!base) markupval(fs, reg);
    return VLOCAL;
  }
  if (singlevaraux(fs->prev, name, v, 0) == VGLOBAL) return VGLOBAL;
  v->u.s.info = indexupvalue(fs, name, v);
  v->k = VUPVAL;
  return VUPVAL;
}

// OFFSET: 0x0043F9C4
// FUNCTION: fn_01927
void singlevar(LexState* ls, expdesc* v) {
  TString* name = str_checkname(ls);
  FuncState* fs = ls->fs;
  if (singlevaraux(fs, name, v, 1) == VGLOBAL) v->u.s.info = luaK_stringK(fs, name);
}

// OFFSET: 0x0043F242
// FUNCTION: fn_01917
void open_func(LexState* ls, FuncState* fs) {
  lua_State* L = ls->L;
  Proto* f = luaF_newproto(L);
  fs->f = f;
  fs->prev = ls->fs;
  fs->ls = ls;
  fs->L = L;
  ls->fs = fs;
  fs->pc = 0;
  fs->lasttarget = -1;
  fs->jpc = NO_JUMP;
  fs->freereg = 0;
  fs->nk = 0;
  fs->np = 0;
  fs->nlocvars = 0;
  fs->nactvar = 0;
  fs->bl = NULL;
  f->source = ls->source;
  f->maxstacksize = 2;
  fs->h = luaH_new(L, 0, 0);
  sethvalue(L, L->top, fs->h);
  incr_top(L);
  setptvalue(L, L->top, f);
  incr_top(L);
}

// OFFSET: 0x0043E25D
// FUNCTION: fn_01890
void close_func(LexState* ls) {
  FuncState* fs = ls->fs;
  Proto* f = fs->f;
  lua_State* L = ls->L;
  removevars(ls, 0);
  luaK_ret(fs, 0, 0);
  luaM_reallocvector(L, f->code, f->sizecode, fs->pc, Instruction);
  f->sizecode = fs->pc;
  luaM_reallocvector(L, f->lineinfo, f->sizelineinfo, fs->pc, int);
  f->sizelineinfo = fs->pc;
  luaM_reallocvector(L, f->k, f->sizek, fs->nk, TValue);
  f->sizek = fs->nk;
  luaM_reallocvector(L, f->p, f->sizep, fs->np, Proto*);
  f->sizep = fs->np;
  luaM_reallocvector(L, f->locvars, f->sizelocvars, fs->nlocvars, LocVar);
  f->sizelocvars = fs->nlocvars;
  luaM_reallocvector(L, f->upvalues, f->sizeupvalues, f->nups, TString*);
  f->sizeupvalues = f->nups;
  ls->fs = fs->prev;
  L->top -= 2;
  if (ls->t.token == TK_NAME || ls->t.token == TK_STRING) {
    TString* s = ls->t.seminfo.ts;
    luaX_newstring(ls, getstr(s), s->tsv.len);
  }
}

// OFFSET: 0x0043F4C6
// FUNCTION: fn_01920
void pushclosure(LexState* ls, FuncState* func, expdesc* v) {
  FuncState* fs = ls->fs;
  Proto* f = fs->f;
  int i = f->sizep;
  luaM_growvector(ls->L, f->p, fs->np, f->sizep, Proto*, MAXARG_Bx, "constant table overflow");
  while (i < f->sizep) f->p[i++] = NULL;
  f->p[fs->np++] = func->f;
  luaC_objbarrier(ls->L, f, func->f);
  init_exp(v, VRELOCABLE, luaK_codeABx(fs, OP_CLOSURE, 0, fs->np - 1));
  for (i = 0; i < func->f->nups; i++) {
    OpCode op = func->upvalues[i].k == VLOCAL ? OP_MOVE : OP_GETUPVAL;
    luaK_codeABC(fs, op, 0, func->upvalues[i].info, 0);
  }
}

// OFFSET: 0x0043F13B
// FUNCTION: fn_01915
Proto* luaY_parser(lua_State* L, ZIO* z, Mbuffer* buff, const char* name) {
  LexState lexstate;
  FuncState funcstate;
  lexstate.buff = buff;
  luaX_setinput(L, &lexstate, z, luaS_newlstr(L, name, strlen(name)));
  open_func(&lexstate, &funcstate);
  funcstate.f->is_vararg = VARARG_ISVARARG;
  luaX_next(&lexstate);
  chunk(&lexstate);
  if (lexstate.t.token != TK_EOS) error_expected(&lexstate, TK_EOS);
  close_func(&lexstate);
  return funcstate.f;
}

// OFFSET: 0x0043F304
// FUNCTION: fn_01918
void parlist(LexState* ls) {
  FuncState* fs = ls->fs;
  Proto* f = fs->f;
  int nparams = 0;
  f->is_vararg = 0;
  if (ls->t.token != ')') {
    do {
      switch (ls->t.token) {
        case TK_NAME:
          new_localvar(ls, str_checkname(ls), nparams++);
          break;
        case TK_DOTS:
          luaX_next(ls);
          new_localvarliteral(ls, "arg", nparams++);
          f->is_vararg = VARARG_HASARG | VARARG_NEEDSARG | VARARG_ISVARARG;
          break;
        default:
          luaX_syntaxerror(ls, "<name> or '...' expected");
      }
    } while (!f->is_vararg && testnext(ls, ','));
  }
  adjustlocalvars(ls, nparams);
  f->numparams = cast_byte(fs->nactvar - (f->is_vararg & VARARG_HASARG));
  luaK_reserveregs(fs, fs->nactvar);
}

// OFFSET: 0x0043DFD1
// FUNCTION: fn_01882
void body(LexState* ls, expdesc* e, int needself, int line) {
  FuncState new_fs;
  open_func(ls, &new_fs);
  new_fs.f->linedefined = line;
  checknext(ls, '(');
  if (needself) {
    new_localvarliteral(ls, "self", 0);
    adjustlocalvars(ls, 1);
  }
  parlist(ls);
  checknext(ls, ')');
  chunk(ls);
  new_fs.f->lastlinedefined = ls->linenumber;
  check_match(ls, TK_END, TK_FUNCTION, line);
  close_func(ls);
  pushclosure(ls, &new_fs, e);
}

// OFFSET: 0x0043E746
// FUNCTION: fn_01899
int explist1(LexState* ls, expdesc* v) {
  int n = 1;
  expr(ls, v);
  while (testnext(ls, ',')) {
    luaK_exp2nextreg(ls->fs, v);
    expr(ls, v);
    n++;
  }
  return n;
}

// OFFSET: 0x0043F026
// FUNCTION: fn_01913
void localfunc(LexState* ls) {
  expdesc v, b;
  FuncState* fs = ls->fs;
  new_localvar(ls, str_checkname(ls), 0);
  init_exp(&v, VLOCAL, fs->freereg);
  luaK_reserveregs(fs, 1);
  adjustlocalvars(ls, 1);
  body(ls, &b, 0, ls->linenumber);
  luaK_storevar(fs, &v, &b);
  getlocvar(fs, fs->nactvar - 1).startpc = fs->pc;
}

// OFFSET: 0x0043F0BC
// FUNCTION: fn_01914
void localstat(LexState* ls) {
  int nvars = 0;
  int nexps = 0;
  expdesc e;
  do {
    new_localvar(ls, str_checkname(ls), nvars++);
  } while (testnext(ls, ','));
  if (testnext(ls, '=')) nexps = explist1(ls, &e);
  else e.k = VVOID;
  adjust_assign(ls, nvars, nexps, &e);
  adjustlocalvars(ls, nvars);
}

// OFFSET: 0x0043FDBC
// FUNCTION: fn_01935
void yindex(LexState* ls, expdesc* v) {
  luaX_next(ls);
  expr(ls, v);
  luaK_exp2val(ls->fs, v);
  checknext(ls, ']');
}

// OFFSET: 0x0043E7FA
// FUNCTION: fn_01901
void field(LexState* ls, expdesc* v) {
  FuncState* fs = ls->fs;
  expdesc key;
  luaK_exp2anyreg(fs, v);
  luaX_next(ls);
  checkname(ls, &key);
  luaK_indexed(fs, v, &key);
}

// OFFSET: 0x0043EFE4
// FUNCTION: fn_01912
void listfield(LexState* ls, ConsControl* cc) {
  expr(ls, &cc->v);
  checklimit(ls->fs, cc->na, MAX_INT, "items in a constructor");
  cc->na++;
  cc->tostore++;
}

// OFFSET: 0x0043F5B9
// FUNCTION: fn_01921
void recfield(LexState* ls, ConsControl* cc) {
  FuncState* fs = ls->fs;
  int reg = fs->freereg;
  expdesc key, val;
  int rkkey;
  if (ls->t.token == TK_NAME) {
    checklimit(fs, cc->nh, MAX_INT, "items in a constructor");
    checkname(ls, &key);
  } else {
    yindex(ls, &key);
  }
  cc->nh++;
  checknext(ls, '=');
  rkkey = luaK_exp2RK(fs, &key);
  expr(ls, &val);
  luaK_codeABC(fs, OP_SETTABLE, cc->t->u.s.info, rkkey, luaK_exp2RK(fs, &val));
  fs->freereg = reg;
}

// INLINED
static __inline void closelistfield(FuncState* fs, ConsControl* cc) {
  if (cc->v.k == VVOID) return;
  luaK_exp2nextreg(fs, &cc->v);
  cc->v.k = VVOID;
  if (cc->tostore == LFIELDS_PER_FLUSH) {
    luaK_setlist(fs, cc->t->u.s.info, cc->na, cc->tostore);
    cc->tostore = 0;
  }
}

// INLINED
static __inline void lastlistfield(FuncState* fs, ConsControl* cc) {
  if (cc->tostore == 0) return;
  if (hasmultret(cc->v.k)) {
    luaK_setreturns(fs, &cc->v, LUA_MULTRET);
    luaK_setlist(fs, cc->t->u.s.info, cc->na, LUA_MULTRET);
    cc->na--;
  } else {
    if (cc->v.k != VVOID) luaK_exp2nextreg(fs, &cc->v);
    luaK_setlist(fs, cc->t->u.s.info, cc->na, cc->tostore);
  }
}

// OFFSET: 0x0043E46A
// FUNCTION: fn_01893
void constructor(LexState* ls, expdesc* t) {
  FuncState* fs = ls->fs;
  int line = ls->linenumber;
  int pc = luaK_codeABC(fs, OP_NEWTABLE, 0, 0, 0);
  ConsControl cc;
  cc.na = cc.nh = cc.tostore = 0;
  init_exp(t, VRELOCABLE, pc);
  cc.t = t;
  init_exp(&cc.v, VVOID, 0);
  luaK_exp2nextreg(ls->fs, t);
  checknext(ls, '{');
  do {
    if (ls->t.token == '}') break;
    closelistfield(fs, &cc);
    switch (ls->t.token) {
      case TK_NAME:
        luaX_lookahead(ls);
        if (ls->lookahead.token != '=') listfield(ls, &cc);
        else recfield(ls, &cc);
        break;
      case '[': recfield(ls, &cc); break;
      default: listfield(ls, &cc); break;
    }
  } while (testnext(ls, ',') || testnext(ls, ';'));
  check_match(ls, '}', '{', line);
  lastlistfield(fs, &cc);
  SETARG_B(fs->f->code[pc], luaO_int2fb(cc.na));
  SETARG_C(fs->f->code[pc], luaO_int2fb(cc.nh));
}

// OFFSET: 0x0043EB89
// FUNCTION: fn_01906
void funcargs(LexState* ls, expdesc* f) {
  FuncState* fs = ls->fs;
  expdesc args;
  int base, nparams;
  int line = ls->linenumber;
  switch (ls->t.token) {
    case '(':
      if (line != ls->lastline) luaX_syntaxerror(ls, "ambiguous syntax (function call x new statement)");
      luaX_next(ls);
      if (ls->t.token == ')') args.k = VVOID;
      else {
        explist1(ls, &args);
        luaK_setreturns(fs, &args, LUA_MULTRET);
      }
      check_match(ls, ')', '(', line);
      break;
    case '{':
      constructor(ls, &args);
      break;
    case TK_STRING:
      codestring(ls, &args, ls->t.seminfo.ts);
      luaX_next(ls);
      break;
    default:
      luaX_syntaxerror(ls, "function arguments expected");
      return;
  }
  base = f->u.s.info;
  if (hasmultret(args.k)) nparams = LUA_MULTRET;
  else {
    if (args.k != VVOID) luaK_exp2nextreg(fs, &args);
    nparams = fs->freereg - (base + 1);
  }
  init_exp(f, VCALL, luaK_codeABC(fs, OP_CALL, base, nparams + 1, 2));
  luaK_fixline(fs, line);
  fs->freereg = base + 1;
}

// INLINED
static __inline void prefixexp(LexState* ls, expdesc* v) {
  switch (ls->t.token) {
    case '(': {
      int line = ls->linenumber;
      luaX_next(ls);
      expr(ls, v);
      check_match(ls, ')', '(', line);
      luaK_dischargevars(ls->fs, v);
      break;
    }
    case TK_NAME: singlevar(ls, v); break;
    default: luaX_syntaxerror(ls, "unexpected symbol");
  }
}

// OFFSET: 0x0043F3B5
// FUNCTION: fn_01919
void primaryexp(LexState* ls, expdesc* v) {
  FuncState* fs = ls->fs;
  prefixexp(ls, v);
  for (;;) {
    switch (ls->t.token) {
      case '.': field(ls, v); break;
      case '[': {
        expdesc key;
        luaK_exp2anyreg(fs, v);
        yindex(ls, &key);
        luaK_indexed(fs, v, &key);
        break;
      }
      case ':': {
        expdesc key;
        luaX_next(ls);
        checkname(ls, &key);
        luaK_self(fs, v, &key);
        funcargs(ls, v);
        break;
      }
      case '(':
      case TK_STRING:
      case '{':
        luaK_exp2nextreg(fs, v);
        funcargs(ls, v);
        break;
      default: return;
    }
  }
}

// OFFSET: 0x0043F8A1
// FUNCTION: fn_01926
void simpleexp(LexState* ls, expdesc* v) {
  switch (ls->t.token) {
    case TK_NUMBER:
      init_exp(v, VKNUM, 0);
      v->u.nval = ls->t.seminfo.r;
      break;
    case TK_STRING: codestring(ls, v, ls->t.seminfo.ts); break;
    case TK_NIL: init_exp(v, VNIL, 0); break;
    case TK_TRUE: init_exp(v, VTRUE, 0); break;
    case TK_FALSE: init_exp(v, VFALSE, 0); break;
    case TK_DOTS: {
      FuncState* fs = ls->fs;
      if (!fs->f->is_vararg) luaX_syntaxerror(ls, "cannot use '...' outside a vararg function");
      fs->f->is_vararg &= ~VARARG_NEEDSARG;
      init_exp(v, VVARARG, luaK_codeABC(fs, OP_VARARG, 0, 1, 0));
      break;
    }
    case '{': constructor(ls, v); return;
    case TK_FUNCTION:
      luaX_next(ls);
      body(ls, v, 0, ls->linenumber);
      return;
    default: primaryexp(ls, v); return;
  }
  luaX_next(ls);
}

// INLINED
static __inline UnOpr getunopr(int op) {
  switch (op) {
    case TK_NOT: return OPR_NOT;
    case '-': return OPR_MINUS;
    case '#': return OPR_LEN;
    default: return OPR_NOUNOPR;
  }
}

#define UNARY_PRIORITY 8

// OFFSET: 0x0043FBFF
// FUNCTION: fn_01931
BinOpr subexpr(LexState* ls, expdesc* v, unsigned int limit) {
  BinOpr op;
  UnOpr uop;
  enterlevel(ls);
  uop = getunopr(ls->t.token);
  if (uop != OPR_NOUNOPR) {
    luaX_next(ls);
    subexpr(ls, v, UNARY_PRIORITY);
    luaK_prefix(ls->fs, uop, v);
  } else simpleexp(ls, v);
  op = getbinopr(ls->t.token);
  while (op != OPR_NOBINOPR && priority[op].left > limit) {
    expdesc v2;
    BinOpr nextop;
    luaX_next(ls);
    luaK_infix(ls->fs, op, v);
    nextop = subexpr(ls, &v2, priority[op].right);
    luaK_posfix(ls->fs, op, v, &v2);
    op = nextop;
  }
  ls->L->nCcalls--;
  return op;
}

// OFFSET: 0x0043DE59
// FUNCTION: fn_01879
void assignment(LexState* ls, LHS_assign* lh, int nvars) {
  expdesc e;
  if (lh->v.k < VLOCAL || lh->v.k > VINDEXED) luaX_syntaxerror(ls, "syntax error");
  if (testnext(ls, ',')) {
    LHS_assign nv;
    nv.prev = lh;
    primaryexp(ls, &nv.v);
    if (nv.v.k == VLOCAL) check_conflict(ls, lh, &nv.v);
    checklimit(ls->fs, nvars, LUAI_MAXCCALLS - ls->L->nCcalls, "variables in assignment");
    assignment(ls, &nv, nvars + 1);
  } else {
    int nexps;
    checknext(ls, '=');
    nexps = explist1(ls, &e);
    if (nexps != nvars) {
      adjust_assign(ls, nvars, nexps, &e);
      if (nexps > nvars) ls->fs->freereg -= nexps - nvars;
    } else {
      luaK_setoneret(ls->fs, &e);
      luaK_storevar(ls->fs, &lh->v, &e);
      return;
    }
  }
  init_exp(&e, VNONRELOC, ls->fs->freereg - 1);
  luaK_storevar(ls->fs, &lh->v, &e);
}

// OFFSET: 0x0043E795
// FUNCTION: fn_01900
void exprstat(LexState* ls) {
  FuncState* fs = ls->fs;
  LHS_assign v;
  primaryexp(ls, &v.v);
  if (v.v.k == VCALL) SETARG_C(getcode(fs, &v.v), 1);
  else {
    v.prev = NULL;
    assignment(ls, &v, 1);
  }
}

// OFFSET: 0x0043ECB0
// FUNCTION: fn_01907
void funcstat(LexState* ls, int line) {
  int needself;
  expdesc v, b;
  luaX_next(ls);
  needself = 0;
  singlevar(ls, &v);
  while (ls->t.token == '.') field(ls, &v);
  if (ls->t.token == ':') {
    needself = 1;
    field(ls, &v);
  }
  body(ls, &b, needself, line);
  luaK_storevar(ls->fs, &v, &b);
  luaK_fixline(ls->fs, line);
}

// OFFSET: 0x0043F7E0
// FUNCTION: fn_01925
void retstat(LexState* ls) {
  FuncState* fs = ls->fs;
  expdesc e;
  int first, nret;
  luaX_next(ls);
  if (block_follow(ls->t.token) || ls->t.token == ';') first = nret = 0;
  else {
    nret = explist1(ls, &e);
    if (hasmultret(e.k)) {
      luaK_setreturns(fs, &e, LUA_MULTRET);
      if (e.k == VCALL && nret == 1) SET_OPCODE(getcode(fs, &e), OP_TAILCALL);
      first = fs->nactvar;
      nret = LUA_MULTRET;
    } else if (nret == 1) first = luaK_exp2anyreg(fs, &e);
    else {
      luaK_exp2nextreg(fs, &e);
      first = fs->nactvar;
    }
  }
  luaK_ret(fs, first, nret);
}

// OFFSET: 0x0043E41C
// FUNCTION: fn_01892
int cond(LexState* ls) {
  expdesc v;
  expr(ls, &v);
  if (v.k == VNIL) v.k = VFALSE;
  luaK_goiftrue(ls->fs, &v);
  return v.f;
}

// OFFSET: 0x0043FCE7
// FUNCTION: fn_01932
int test_then_block(LexState* ls) {
  int condexit;
  luaX_next(ls);
  condexit = cond(ls);
  checknext(ls, TK_THEN);
  block(ls);
  return condexit;
}

// OFFSET: 0x0043EDD9
// FUNCTION: fn_01909
void ifstat(LexState* ls, int line) {
  FuncState* fs = ls->fs;
  int escapelist = NO_JUMP;
  int flist = test_then_block(ls);
  while (ls->t.token == TK_ELSEIF) {
    luaK_concat(fs, &escapelist, luaK_jump(fs));
    luaK_patchtohere(fs, flist);
    flist = test_then_block(ls);
  }
  if (ls->t.token == TK_ELSE) {
    luaK_concat(fs, &escapelist, luaK_jump(fs));
    luaK_patchtohere(fs, flist);
    luaX_next(ls);
    block(ls);
  } else luaK_concat(fs, &escapelist, flist);
  luaK_patchtohere(fs, escapelist);
  check_match(ls, TK_END, TK_IF, line);
}

// OFFSET: 0x0043FD38
// FUNCTION: fn_01934
void whilestat(LexState* ls, int line) {
  FuncState* fs = ls->fs;
  int whileinit, condexit;
  BlockCnt bl;
  luaX_next(ls);
  whileinit = luaK_getlabel(fs);
  condexit = cond(ls);
  enterblock(fs, &bl, 1);
  checknext(ls, TK_DO);
  block(ls);
  luaK_patchlist(fs, luaK_jump(fs), whileinit);
  check_match(ls, TK_END, TK_WHILE, line);
  leaveblock(fs);
  luaK_patchtohere(fs, condexit);
}

// OFFSET: 0x0043F73D
// FUNCTION: fn_01924
void repeatstat(LexState* ls, int line) {
  FuncState* fs = ls->fs;
  int repeat_init = luaK_getlabel(fs);
  int condexit;
  BlockCnt loop, scope;
  enterblock(fs, &loop, 1);
  enterblock(fs, &scope, 0);
  luaX_next(ls);
  chunk(ls);
  check_match(ls, TK_UNTIL, TK_REPEAT, line);
  condexit = cond(ls);
  if (!scope.upval) leaveblock(fs);
  else {
    breakstat(ls);
    luaK_patchtohere(ls->fs, condexit);
    leaveblock(fs);
    condexit = luaK_jump(fs);
  }
  luaK_patchlist(ls->fs, condexit, repeat_init);
  leaveblock(fs);
}

// OFFSET: 0x0043E703
// FUNCTION: fn_01898
expkind exp1(LexState* ls) {
  expdesc e;
  expkind k;
  expr(ls, &e);
  k = e.k;
  luaK_exp2nextreg(ls->fs, &e);
  return k;
}

#define luaK_codeAsBx(fs, op, a, sbx) luaK_codeABx(fs, op, a, (sbx) + MAXARG_sBx)

// OFFSET: 0x0043E84A
// FUNCTION: fn_01902
void forbody(LexState* ls, int base, int line, int nvars, int isnum) {
  FuncState* fs = ls->fs;
  BlockCnt bl;
  int prep, endfor;
  adjustlocalvars(ls, 3);
  checknext(ls, TK_DO);
  prep = isnum ? luaK_codeAsBx(fs, OP_FORPREP, base, NO_JUMP) : luaK_jump(fs);
  enterblock(fs, &bl, 0);
  adjustlocalvars(ls, nvars);
  luaK_reserveregs(fs, nvars);
  block(ls);
  leaveblock(fs);
  luaK_patchtohere(fs, prep);
  if (isnum) endfor = luaK_codeAsBx(fs, OP_FORLOOP, base, NO_JUMP);
  else endfor = luaK_codeABC(fs, OP_TFORLOOP, base, 0, nvars);
  luaK_fixline(fs, line);
  if (!isnum) endfor = luaK_jump(fs);
  luaK_patchlist(fs, endfor, prep + 1);
}

// OFFSET: 0x0043E925
// FUNCTION: fn_01903
void forlist(LexState* ls, TString* name) {
  FuncState* fs = ls->fs;
  expdesc e;
  int nvars = 0;
  int line;
  int base = fs->freereg;
  new_localvarliteral(ls, "(for generator)", nvars++);
  new_localvarliteral(ls, "(for state)", nvars++);
  new_localvarliteral(ls, "(for control)", nvars++);
  new_localvar(ls, name, nvars++);
  while (testnext(ls, ',')) new_localvar(ls, str_checkname(ls), nvars++);
  checknext(ls, TK_IN);
  line = ls->linenumber;
  adjust_assign(ls, 3, explist1(ls, &e), &e);
  luaK_checkstack(fs, 3);
  forbody(ls, base, line, nvars - 3, 0);
}

// OFFSET: 0x0043EA25
// FUNCTION: fn_01904
void fornum(LexState* ls, TString* name, int line) {
  FuncState* fs = ls->fs;
  int base = fs->freereg;
  new_localvarliteral(ls, "(for index)", 0);
  new_localvarliteral(ls, "(for limit)", 1);
  new_localvarliteral(ls, "(for step)", 2);
  new_localvar(ls, name, 3);
  checknext(ls, '=');
  exp1(ls);
  checknext(ls, ',');
  exp1(ls);
  if (testnext(ls, ',')) exp1(ls);
  else {
    luaK_codeABx(fs, OP_LOADK, fs->freereg, luaK_numberK(fs, 1));
    luaK_reserveregs(fs, 1);
  }
  forbody(ls, base, line, 1, 1);
}

// OFFSET: 0x0043EB06
// FUNCTION: fn_01905
void forstat(LexState* ls, int line) {
  FuncState* fs = ls->fs;
  BlockCnt bl;
  TString* name;
  enterblock(fs, &bl, 1);
  luaX_next(ls);
  name = str_checkname(ls);
  switch (ls->t.token) {
    case '=': fornum(ls, name, line); break;
    case ',':
    case TK_IN: forlist(ls, name); break;
    default: luaX_syntaxerror(ls, "'=' or 'in' expected");
  }
  check_match(ls, TK_END, TK_FOR, line);
  leaveblock(fs);
}

// OFFSET: 0x0043FAC8
// FUNCTION: fn_01929
int statement(LexState* ls) {
  int line = ls->linenumber;
  switch (ls->t.token) {
    case TK_IF: ifstat(ls, line); break;
    case TK_WHILE: whilestat(ls, line); break;
    case TK_DO:
      luaX_next(ls);
      block(ls);
      check_match(ls, TK_END, TK_DO, line);
      break;
    case TK_FOR: forstat(ls, line); break;
    case TK_REPEAT: repeatstat(ls, line); break;
    case TK_FUNCTION: funcstat(ls, line); break;
    case TK_LOCAL:
      luaX_next(ls);
      if (testnext(ls, TK_FUNCTION)) localfunc(ls);
      else localstat(ls);
      break;
    case TK_RETURN:
      retstat(ls);
      return 1;
    case TK_BREAK:
      luaX_next(ls);
      breakstat(ls);
      return 1;
    default: exprstat(ls); break;
  }
  return 0;
}
