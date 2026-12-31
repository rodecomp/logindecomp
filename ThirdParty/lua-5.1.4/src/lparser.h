#pragma once

#include "llimits.h"
#include "lobject.h"
#include "lzio.h"

#ifndef LUAI_MAXUPVALUES
#define LUAI_MAXUPVALUES 60
#endif

#ifndef LUAI_MAXVARS
#define LUAI_MAXVARS 200
#endif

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
    /* 0000 */ struct {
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

struct BlockCnt;
struct LexState;

typedef struct FuncState {
  /* 0000 */ Proto* f;
  /* 0004 */ Table* h;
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
