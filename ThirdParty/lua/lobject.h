#ifndef lobject_h
#define lobject_h

#include <stdarg.h>
#include "llimits.h"
#include "lua.h"

#define LAST_TAG LUA_TTHREAD
#define NUM_TAGS (LAST_TAG + 1)

#define LUA_TPROTO (LAST_TAG + 1)
#define LUA_TUPVAL (LAST_TAG + 2)
#define LUA_TDEADKEY (LAST_TAG + 3)

typedef union GCObject GCObject;

typedef struct GCheader {
  /* 0000 */ GCObject *next;
  /* 0004 */ lu_byte tt;
  /* 0005 */ lu_byte marked;
} GCheader;

typedef union {
  GCObject *gc;
  void *p;
  lua_Number n;
  int b;
} Value;

typedef struct lua_TValue {
  /* 0000 */ Value value;
  /* 0008 */ int tt;
} TValue;

#define ttisnil(o) (ttype(o) == LUA_TNIL)
#define ttisnumber(o) (ttype(o) == LUA_TNUMBER)
#define ttisstring(o) (ttype(o) == LUA_TSTRING)
#define ttistable(o) (ttype(o) == LUA_TTABLE)
#define ttisfunction(o) (ttype(o) == LUA_TFUNCTION)
#define ttisboolean(o) (ttype(o) == LUA_TBOOLEAN)
#define ttisuserdata(o) (ttype(o) == LUA_TUSERDATA)
#define ttisthread(o) (ttype(o) == LUA_TTHREAD)
#define ttislightuserdata(o) (ttype(o) == LUA_TLIGHTUSERDATA)

#define ttype(o) ((o)->tt)
#define gcvalue(o) check_exp(iscollectable(o), (o)->value.gc)
#define pvalue(o) check_exp(ttislightuserdata(o), (o)->value.p)
#define nvalue(o) check_exp(ttisnumber(o), (o)->value.n)
#define rawtsvalue(o) check_exp(ttisstring(o), &(o)->value.gc->ts)
#define tsvalue(o) (&rawtsvalue(o)->tsv)
#define rawuvalue(o) check_exp(ttisuserdata(o), &(o)->value.gc->u)
#define uvalue(o) (&rawuvalue(o)->uv)
#define clvalue(o) check_exp(ttisfunction(o), &(o)->value.gc->cl)
#define hvalue(o) check_exp(ttistable(o), &(o)->value.gc->h)
#define bvalue(o) check_exp(ttisboolean(o), (o)->value.b)
#define thvalue(o) check_exp(ttisthread(o), &(o)->value.gc->th)

#define l_isfalse(o) (ttisnil(o) || (ttisboolean(o) && bvalue(o) == 0))

#define checkconsistency(obj) lua_assert(!iscollectable(obj) || (ttype(obj) == (obj)->value.gc->gch.tt))
#define checkliveness(g, obj) lua_assert(!iscollectable(obj) || ((ttype(obj) == (obj)->value.gc->gch.tt) && !isdead(g, (obj)->value.gc)))

#define setnilvalue(obj) ((obj)->tt = LUA_TNIL)

#define setobj(L, obj1, obj2) { const TValue *o2 = (obj2); TValue *o1 = (obj1); o1->value = o2->value; o1->tt = o2->tt; checkliveness(G(L), o1); }

#define iscollectable(o) (ttype(o) >= LUA_TSTRING)

typedef TValue *StkId;

typedef union TString {
  L_Umaxalign dummy;
  struct {
    /* 0000 */ GCObject *next;
    /* 0004 */ lu_byte tt;
    /* 0005 */ lu_byte marked;
    /* 0006 */ lu_byte reserved;
    /* 0008 */ unsigned int hash;
    /* 000C */ size_t len;
  } tsv;
} TString;

#define getstr(ts) cast(const char *, (ts) + 1)
#define svalue(o) getstr(rawtsvalue(o))

typedef union Udata {
  L_Umaxalign dummy;
  struct {
    /* 0000 */ GCObject *next;
    /* 0004 */ lu_byte tt;
    /* 0005 */ lu_byte marked;
    /* 0008 */ struct Table *metatable;
    /* 000C */ struct Table *env;
    /* 0010 */ size_t len;
  } uv;
} Udata;

typedef struct Proto {
  /* 0000 */ GCObject *next;
  /* 0004 */ lu_byte tt;
  /* 0005 */ lu_byte marked;
  /* 0008 */ TValue *k;
  /* 000C */ Instruction *code;
  /* 0010 */ struct Proto **p;
  /* 0014 */ int *lineinfo;
  /* 0018 */ struct LocVar *locvars;
  /* 001C */ TString **upvalues;
  /* 0020 */ TString *source;
  /* 0024 */ int sizeupvalues;
  /* 0028 */ int sizek;
  /* 002C */ int sizecode;
  /* 0030 */ int sizelineinfo;
  /* 0034 */ int sizep;
  /* 0038 */ int sizelocvars;
  /* 003C */ int linedefined;
  /* 0040 */ int lastlinedefined;
  /* 0044 */ GCObject *gclist;
  /* 0048 */ lu_byte nups;
  /* 0049 */ lu_byte numparams;
  /* 004A */ lu_byte is_vararg;
  /* 004B */ lu_byte maxstacksize;
} Proto;

typedef struct LocVar {
  /* 0000 */ TString *varname;
  /* 0004 */ int startpc;
  /* 0008 */ int endpc;
} LocVar;

typedef struct UpVal {
  /* 0000 */ GCObject *next;
  /* 0004 */ lu_byte tt;
  /* 0005 */ lu_byte marked;
  /* 0008 */ TValue *v;
  /* 0010 */ union {
    TValue value;
    struct {
      /* 0000 */ struct UpVal *prev;
      /* 0004 */ struct UpVal *next;
    } l;
  } u;
} UpVal;

typedef struct CClosure {
  /* 0000 */ GCObject *next;
  /* 0004 */ lu_byte tt;
  /* 0005 */ lu_byte marked;
  /* 0006 */ lu_byte isC;
  /* 0007 */ lu_byte nupvalues;
  /* 0008 */ GCObject *gclist;
  /* 000C */ struct Table *env;
  /* 0010 */ lua_CFunction f;
  /* 0018 */ TValue upvalue[1];
} CClosure;

typedef struct LClosure {
  /* 0000 */ GCObject *next;
  /* 0004 */ lu_byte tt;
  /* 0005 */ lu_byte marked;
  /* 0006 */ lu_byte isC;
  /* 0007 */ lu_byte nupvalues;
  /* 0008 */ GCObject *gclist;
  /* 000C */ struct Table *env;
  /* 0010 */ struct Proto *p;
  /* 0014 */ UpVal *upvals[1];
} LClosure;

typedef union Closure {
  CClosure c;
  LClosure l;
} Closure;

#define iscfunction(o) (ttype(o) == LUA_TFUNCTION && clvalue(o)->c.isC)
#define isLfunction(o) (ttype(o) == LUA_TFUNCTION && !clvalue(o)->c.isC)

typedef union TKey {
  struct {
    /* 0000 */ Value value;
    /* 0008 */ int tt;
    /* 000C */ struct Node *next;
  } nk;
  TValue tvk;
} TKey;

typedef struct Node {
  /* 0000 */ TValue i_val;
  /* 0010 */ TKey i_key;
} Node;

typedef struct Table {
  /* 0000 */ GCObject *next;
  /* 0004 */ lu_byte tt;
  /* 0005 */ lu_byte marked;
  /* 0006 */ lu_byte flags;
  /* 0007 */ lu_byte lsizenode;
  /* 0008 */ struct Table *metatable;
  /* 000C */ TValue *array;
  /* 0010 */ Node *node;
  /* 0014 */ Node *lastfree;
  /* 0018 */ GCObject *gclist;
  /* 001C */ int sizearray;
} Table;

#define lmod(s, size) (check_exp((size & (size - 1)) == 0, (cast(int, (s) & ((size) - 1)))))
#define twoto(x) (1 << (x))
#define sizenode(t) (twoto((t)->lsizenode))

#define luaO_nilobject (&luaO_nilobject_)

extern const TValue luaO_nilobject_;

#define ceillog2(x) (luaO_log2((x) - 1) + 1)

LUAI_FUNC int luaO_rawequalObj(const TValue *t1, const TValue *t2);
LUAI_FUNC int luaO_log2(unsigned int x);

#endif
