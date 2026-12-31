#ifndef lconfig_h
#define lconfig_h

#include <limits.h>
#include <stddef.h>

#define LUAI_FUNC

#define LUA_IDSIZE 60

#define LUA_NUMBER double
#define LUA_NUMBER_DOUBLE
#define LUAI_UACNUMBER double

#define LUA_INTEGER ptrdiff_t

#define LUAI_BITSINT 32
#define LUAI_UINT32 unsigned int
#define LUAI_INT32 int
#define LUAI_MAXINT32 INT_MAX
#define LUAI_UMEM size_t
#define LUAI_MEM ptrdiff_t

#define LUAI_MAXCALLS 20000
#define LUAI_MAXCSTACK 8000
#define LUAI_MAXCCALLS 200
#define LUAI_MAXVARS 200
#define LUAI_MAXUPVALUES 60

#define LUA_MINSTACK 20

#define LUAI_USER_ALIGNMENT_T union { double u; void *s; long l; }

#define LUAI_THROW(L, c) longjmp((c)->b, 1)
#define LUAI_TRY(L, c, a) if (setjmp((c)->b) == 0) { a }
#define luai_jmpbuf jmp_buf

#define LUAI_EXTRASPACE 0

#define luai_numeq(a, b) ((a) == (b))
#define luai_numisnan(a) (!luai_numeq((a), (a)))

#define lua_number2int(i, d) __asm { __asm fld d __asm fistp i }
#define lua_number2integer(i, d) ((i) = (lua_Integer)(d))

#define luai_apicheck(L, o) { (void)L; }

#endif
