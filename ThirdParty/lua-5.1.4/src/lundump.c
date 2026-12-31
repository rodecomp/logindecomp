#include <string.h>
#include "lua.h"
#include "lstate.h"
#include "lundump.h"

typedef struct LoadState {
  /* 0000 */ lua_State* L;
  /* 0004 */ ZIO* Z;
  /* 0008 */ Mbuffer* b;
  /* 000C */ const char* name;
} LoadState;

LUAI_FUNC const char* fn_01395(lua_State*, const char*, ...);
LUAI_FUNC char* fn_01403(lua_State*, Mbuffer*, size_t);
LUAI_FUNC int fn_01428(const Proto*);
LUAI_FUNC void luaD_growstack(lua_State*, int);
LUAI_FUNC void luaD_throw(lua_State*, int);
LUAI_FUNC Proto* fn_01476(lua_State*);
LUAI_FUNC TString* luaS_newlstr(lua_State*, const char*, size_t);
LUAI_FUNC void* fn_01857(lua_State*, void*, size_t, size_t);
LUAI_FUNC void* luaM_toobig(lua_State*);

#define LUA_ERRSYNTAX 3
#define luaM_newvector(L, n, type) \
  cast(type*, cast(size_t, (n) + 1) <= MAX_SIZET / sizeof(type) ? fn_01857(L, NULL, 0, (n) * sizeof(type)) : luaM_toobig(L))

static Proto* LoadFunction(LoadState* S, TString* parent);

// OFFSET: 0x00440373
// FUNCTION: fn_01943
static void error(LoadState* S, const char* why) {
  fn_01395(S->L, "%s: %s in precompiled chunk", S->name, why);
  luaD_throw(S->L, LUA_ERRSYNTAX);
}

// OFFSET: 0x0043FDED
// FUNCTION: fn_01936
static void LoadBlock(LoadState* S, void* b, size_t size) {
  if (luaZ_read(S->Z, b, size) != 0) error(S, "unexpected end");
}

// OFFSET: 0x0043FE19
// FUNCTION: fn_01937
static int LoadChar(LoadState* S) {
  char x;
  LoadBlock(S, &x, sizeof(x));
  return x;
}

// OFFSET: 0x004402F4
// FUNCTION: fn_01941
static int LoadInt(LoadState* S) {
  int x;
  LoadBlock(S, &x, sizeof(x));
  if (x < 0) error(S, "bad integer");
  return x;
}

// OFFSET: 0x00440324
// FUNCTION: fn_01942
static TString* LoadString(LoadState* S) {
  size_t size;
  char* str;
  LoadBlock(S, &size, sizeof(size));
  if (size == 0) return NULL;
  str = fn_01403(S->L, S->b, size);
  LoadBlock(S, str, size);
  return luaS_newlstr(S->L, str, size - 1);
}

// OFFSET: 0x0043FE34
// FUNCTION: fn_01938
static void LoadConstants(LoadState* S, Proto* f) {
  int i;
  int n = LoadInt(S);
  f->k = luaM_newvector(S->L, n, TValue);
  f->sizek = n;
  for (i = 0; i < n; i++) setnilvalue(&f->k[i]);
  for (i = 0; i < n; i++) {
    TValue* o = &f->k[i];
    switch (LoadChar(S)) {
      case LUA_TNIL:
        setnilvalue(o);
        break;
      case LUA_TBOOLEAN:
        setbvalue(o, LoadChar(S) != 0);
        break;
      case LUA_TNUMBER: {
        lua_Number x;
        LoadBlock(S, &x, sizeof(x));
        setnvalue(o, x);
        break;
      }
      case LUA_TSTRING:
        o->value.gc = cast(GCObject*, LoadString(S));
        o->tt = LUA_TSTRING;
        break;
      default:
        error(S, "bad constant");
    }
  }

  n = LoadInt(S);
  f->p = luaM_newvector(S->L, n, Proto*);
  f->sizep = n;
  for (i = 0; i < n; i++) f->p[i] = NULL;
  for (i = 0; i < n; i++) f->p[i] = LoadFunction(S, f->source);
}

// OFFSET: 0x00440016
// FUNCTION: fn_01939
static void LoadDebug(LoadState* S, Proto* f) {
  int i;
  int n = LoadInt(S);
  f->lineinfo = luaM_newvector(S->L, n, int);
  f->sizelineinfo = n;
  LoadBlock(S, f->lineinfo, n * sizeof(int));

  n = LoadInt(S);
  f->locvars = luaM_newvector(S->L, n, LocVar);
  f->sizelocvars = n;
  for (i = 0; i < n; i++) f->locvars[i].varname = NULL;
  for (i = 0; i < n; i++) {
    f->locvars[i].varname = LoadString(S);
    f->locvars[i].startpc = LoadInt(S);
    f->locvars[i].endpc = LoadInt(S);
  }

  n = LoadInt(S);
  f->upvalues = luaM_newvector(S->L, n, TString*);
  f->sizeupvalues = n;
  for (i = 0; i < n; i++) f->upvalues[i] = NULL;
  for (i = 0; i < n; i++) f->upvalues[i] = LoadString(S);
}

// OFFSET: 0x004401C8
// FUNCTION: fn_01940
static Proto* LoadFunction(LoadState* S, TString* parent) {
  Proto* f;
  int n;
  if (++S->L->nCcalls > LUAI_MAXCCALLS) error(S, "code too deep");
  f = fn_01476(S->L);
  {
    TValue* o = S->L->top;
    o->value.gc = cast(GCObject*, f);
    o->tt = LUA_TPROTO;
  }
  if (cast(char*, S->L->stack_last) - cast(char*, S->L->top) <= cast(int, sizeof(TValue))) luaD_growstack(S->L, 1);
  S->L->top++;

  f->source = LoadString(S);
  if (f->source == NULL) f->source = parent;
  f->linedefined = LoadInt(S);
  f->lastlinedefined = LoadInt(S);
  f->nups = cast_byte(LoadChar(S));
  f->numparams = cast_byte(LoadChar(S));
  f->is_vararg = cast_byte(LoadChar(S));
  f->maxstacksize = cast_byte(LoadChar(S));

  n = LoadInt(S);
  f->code = luaM_newvector(S->L, n, Instruction);
  f->sizecode = n;
  LoadBlock(S, f->code, n * sizeof(Instruction));
  LoadConstants(S, f);
  LoadDebug(S, f);
  if (!fn_01428(f)) error(S, "bad code");
  S->L->top--;
  S->L->nCcalls--;
  return f;
}

// OFFSET: 0x004403C3
// FUNCTION: fn_01945
Proto* fn_01945(lua_State* L, ZIO* Z, Mbuffer* buff, const char* name) {
  // GLOBAL: gl_00197
  static char signature[] = LUA_SIGNATURE;
  LoadState S;
  char expected[LUAC_HEADERSIZE];
  char actual[LUAC_HEADERSIZE];
  if (*name == '@' || *name == '=') S.name = name + 1;
  else if (*name == signature[0]) S.name = "binary string";
  else S.name = name;
  S.L = L;
  S.Z = Z;
  S.b = buff;

  luaU_header(expected);
  LoadBlock(&S, actual, sizeof(actual));
  if (memcmp(expected, actual, sizeof(expected)) != 0) error(&S, "bad header");
  return LoadFunction(&S, luaS_newlstr(L, "=?", 2));
}

// OFFSET: 0x0044039B
// FUNCTION: fn_01944
void luaU_header(char* h) {
  int x = 1;
  memcpy(h, LUA_SIGNATURE, sizeof(LUA_SIGNATURE) - 1);
  h += sizeof(LUA_SIGNATURE) - 1;
  *h++ = LUAC_VERSION;
  *h++ = LUAC_FORMAT;
  *h++ = *(char*)&x;
  *h++ = sizeof(int);
  *h++ = sizeof(size_t);
  *h++ = sizeof(Instruction);
  *h++ = sizeof(lua_Number);
  *h++ = ((lua_Number)0.5 == 0);
}
