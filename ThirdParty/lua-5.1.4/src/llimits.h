#pragma once

#include <limits.h>
#include <stddef.h>
#include "lua.h"

typedef LUAI_UINT32 lu_int32;
typedef LUAI_UMEM lu_mem;
typedef LUAI_MEM l_mem;
typedef unsigned char lu_byte;

#define MAX_SIZET ((size_t)(~(size_t)0) - 2)
#define MAX_LUMEM ((lu_mem)(~(lu_mem)0) - 2)
#define MAX_INT (INT_MAX - 2)

typedef double L_Umaxalign;
typedef double l_uacNumber;

#define lua_assert(c) ((void)0)
#define check_exp(c, e) (e)
#define api_check(l, e)

#define UNUSED(x) ((void)(x))

#define cast(t, exp) ((t)(exp))
#define cast_byte(i) cast(lu_byte, (i))
#define cast_num(i) cast(lua_Number, (i))
#define cast_int(i) cast(int, (i))

typedef lu_int32 Instruction;

#define MAXSTACK 250
#define MINSTRTABSIZE 32
#define LUA_MINBUFFER 32
