#pragma once

#include "lobject.h"
#include "lzio.h"

#define FIRST_RESERVED 257

enum RESERVED {
  TK_AND = FIRST_RESERVED,
  TK_BREAK,
  TK_DO,
  TK_ELSE,
  TK_ELSEIF,
  TK_END,
  TK_FALSE,
  TK_FOR,
  TK_FUNCTION,
  TK_IF,
  TK_IN,
  TK_LOCAL,
  TK_NIL,
  TK_NOT,
  TK_OR,
  TK_REPEAT,
  TK_RETURN,
  TK_THEN,
  TK_TRUE,
  TK_UNTIL,
  TK_WHILE,
  TK_CONCAT,
  TK_DOTS,
  TK_EQ,
  TK_GE,
  TK_LE,
  TK_NE,
  TK_NUMBER,
  TK_NAME,
  TK_STRING,
  TK_EOS
};

#define NUM_RESERVED (cast(int, TK_WHILE - FIRST_RESERVED + 1))

typedef union {
  /* 0000 */ lua_Number r;
  /* 0000 */ TString* ts;
} SemInfo;

typedef struct Token {
  /* 0000 */ int token;
  /* 0008 */ SemInfo seminfo;
} Token;

struct FuncState;

typedef struct LexState {
  /* 0000 */ int current;
  /* 0004 */ int linenumber;
  /* 0008 */ int lastline;
  /* 0010 */ Token t;
  /* 0020 */ Token lookahead;
  /* 0030 */ struct FuncState* fs;
  /* 0034 */ struct lua_State* L;
  /* 0038 */ ZIO* z;
  /* 003C */ Mbuffer* buff;
  /* 0040 */ TString* source;
  /* 0044 */ char decpoint;
} LexState;

extern const char* const luaX_tokens[];
