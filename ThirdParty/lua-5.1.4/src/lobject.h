#pragma once

#include "llimits.h"
#include "lua.h"

#define LAST_TAG LUA_TTHREAD
#define NUM_TAGS (LAST_TAG + 1)

#define LUA_TPROTO (LAST_TAG + 1)
#define LUA_TUPVAL (LAST_TAG + 2)
#define LUA_TDEADKEY (LAST_TAG + 3)

typedef union GCObject GCObject;

#define CommonHeader /* 0000 */ GCObject* next; /* 0004 */ lu_byte tt; /* 0005 */ lu_byte marked

typedef struct GCheader {
  CommonHeader;
} GCheader;

typedef union {
  /* 0000 */ GCObject* gc;
  /* 0000 */ void* p;
  /* 0000 */ lua_Number n;
  /* 0000 */ int b;
} Value;

#define TValuefields /* 0000 */ Value value; /* 0008 */ int tt

typedef struct lua_TValue {
  TValuefields;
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

#define iscollectable(o) (ttype(o) >= LUA_TSTRING)

#define setnilvalue(obj) ((obj)->tt = LUA_TNIL)

#define setnvalue(obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.n = (x); \
    i_o->tt = LUA_TNUMBER; \
  }

#define setpvalue(obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.p = (x); \
    i_o->tt = LUA_TLIGHTUSERDATA; \
  }

#define setbvalue(obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.b = (x); \
    i_o->tt = LUA_TBOOLEAN; \
  }

#define sethvalue(L, obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.gc = cast(GCObject*, (x)); \
    i_o->tt = LUA_TTABLE; \
  }

#define setthvalue(L, obj, x) \
  { \
    TValue* i_o = (obj); \
    i_o->value.gc = cast(GCObject*, (x)); \
    i_o->tt = LUA_TTHREAD; \
  }

#define setobj(L, obj1, obj2) \
  { \
    const TValue* o2 = (obj2); \
    TValue* o1 = (obj1); \
    o1->value = o2->value; \
    o1->tt = o2->tt; \
  }

#define setobjs2s setobj
#define setobj2s setobj

typedef TValue* StkId;

typedef union TString {
  /* 0000 */ L_Umaxalign dummy;
  /* 0000 */ struct {
    CommonHeader;
    /* 0006 */ lu_byte reserved;
    /* 0008 */ unsigned int hash;
    /* 000C */ size_t len;
  } tsv;
} TString;

#define getstr(ts) cast(const char*, (ts) + 1)
#define svalue(o) getstr(rawtsvalue(o))

typedef union Udata {
  /* 0000 */ L_Umaxalign dummy;
  /* 0000 */ struct {
    CommonHeader;
    /* 0008 */ struct Table* metatable;
    /* 000C */ struct Table* env;
    /* 0010 */ size_t len;
  } uv;
} Udata;

typedef struct Proto {
  CommonHeader;
  /* 0008 */ TValue* k;
  /* 000C */ Instruction* code;
  /* 0010 */ struct Proto** p;
  /* 0014 */ int* lineinfo;
  /* 0018 */ struct LocVar* locvars;
  /* 001C */ TString** upvalues;
  /* 0020 */ TString* source;
  /* 0024 */ int sizeupvalues;
  /* 0028 */ int sizek;
  /* 002C */ int sizecode;
  /* 0030 */ int sizelineinfo;
  /* 0034 */ int sizep;
  /* 0038 */ int sizelocvars;
  /* 003C */ int linedefined;
  /* 0040 */ int lastlinedefined;
  /* 0044 */ GCObject* gclist;
  /* 0048 */ lu_byte nups;
  /* 0049 */ lu_byte numparams;
  /* 004A */ lu_byte is_vararg;
  /* 004B */ lu_byte maxstacksize;
} Proto;

#define VARARG_HASARG 1
#define VARARG_ISVARARG 2
#define VARARG_NEEDSARG 4

typedef struct LocVar {
  /* 0000 */ TString* varname;
  /* 0004 */ int startpc;
  /* 0008 */ int endpc;
} LocVar;

typedef struct UpVal {
  CommonHeader;
  /* 0008 */ TValue* v;
  /* 000C */ union {
    /* 0000 */ TValue value;
    /* 0000 */ struct {
      /* 0000 */ struct UpVal* prev;
      /* 0004 */ struct UpVal* next;
    } l;
  } u;
} UpVal;

#define ClosureHeader CommonHeader; /* 0006 */ lu_byte isC; /* 0007 */ lu_byte nupvalues; /* 0008 */ GCObject* gclist; /* 000C */ struct Table* env

typedef struct CClosure {
  ClosureHeader;
  /* 0010 */ lua_CFunction f;
  /* 0018 */ TValue upvalue[1];
} CClosure;

typedef struct LClosure {
  ClosureHeader;
  /* 0010 */ struct Proto* p;
  /* 0014 */ UpVal* upvals[1];
} LClosure;

typedef union Closure {
  /* 0000 */ CClosure c;
  /* 0000 */ LClosure l;
} Closure;

#define iscfunction(o) (ttype(o) == LUA_TFUNCTION && clvalue(o)->c.isC)
#define isLfunction(o) (ttype(o) == LUA_TFUNCTION && !clvalue(o)->c.isC)

typedef union TKey {
  /* 0000 */ struct {
    TValuefields;
    /* 000C */ struct Node* next;
  } nk;
  /* 0000 */ TValue tvk;
} TKey;

typedef struct Node {
  /* 0000 */ TValue i_val;
  /* 0010 */ TKey i_key;
} Node;

typedef struct Table {
  CommonHeader;
  /* 0006 */ lu_byte flags;
  /* 0007 */ lu_byte lsizenode;
  /* 0008 */ struct Table* metatable;
  /* 000C */ TValue* array;
  /* 0010 */ Node* node;
  /* 0014 */ Node* lastfree;
  /* 0018 */ GCObject* gclist;
  /* 001C */ int sizearray;
} Table;

#define luaO_nilobject (&luaO_nilobject_)

extern const TValue luaO_nilobject_;

LUAI_FUNC int luaO_int2fb(unsigned int x);
LUAI_FUNC int luaO_fb2int(int x);
LUAI_FUNC int luaO_rawequalObj(const TValue* t1, const TValue* t2);
LUAI_FUNC int luaO_str2d(const char* s, lua_Number* result);
LUAI_FUNC int luaO_log2(unsigned int x);
LUAI_FUNC void luaO_chunkid(char* out, const char* source, size_t bufflen);
LUAI_FUNC const char* luaO_pushfstring(lua_State* L, const char* fmt, ...);
