#pragma once

#include <stddef.h>

#define LUA_API extern
#define LUAI_FUNC extern
#define LUAI_DATA extern

#define LUA_NUMBER double
#define LUA_INTEGER ptrdiff_t
#define LUAI_UINT32 unsigned int
#define LUAI_INT32 int
#define LUAI_MAXINT32 INT_MAX
#define LUAI_UMEM size_t
#define LUAI_MEM ptrdiff_t

#define LUA_IDSIZE 60
#define LUAI_MAXCSTACK 8000
#define LUAI_MAXCALLS 20000
#define LUAI_MAXCCALLS 200
#define LUA_MINSTACK 20

#define lua_str2number(s, p) strtod((s), (p))
#define luai_numeq(a, b) ((a) == (b))
#define lua_number2int(i, d) __asm { __asm fld d __asm fistp i }
#define lua_number2integer(i, n) lua_number2int(i, n)
#define lua_lock(L) ((void)0)
#define lua_unlock(L) ((void)0)
