#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lua.h"
#include "llimits.h"
#include "lobject.h"

// GLOBAL: gl_00097
const TValue luaO_nilobject_ = {{NULL}, LUA_TNIL};

// OFFSET: 0x0042F6D9
// FUNCTION: fn_01393
int luaO_int2fb(unsigned int x) {
  int e = 0;
  while (x >= 16) {
    x = (x + 1) >> 1;
    e++;
  }
  if (x < 8) {
    return x;
  } else {
    return ((e + 1) << 3) | (cast_int(x) - 8);
  }
}

// OFFSET: 0x0042F6BE
// FUNCTION: fn_01392
int luaO_fb2int(int x) {
  int e = (x >> 3) & 31;
  if (e == 0) {
    return x;
  } else {
    return ((x & 7) + 8) << (e - 1);
  }
}

// OFFSET: 0x0042F703
// FUNCTION: fn_01394
int luaO_log2(unsigned int x) {
  // GLOBAL: gl_00050
  static const lu_byte log_2[256] = {
    0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8
  };
  int l = -1;
  while (x >= 256) {
    l += 8;
    x >>= 8;
  }
  return l + log_2[x];
}

// OFFSET: 0x0042F921
// FUNCTION: fn_01397
int luaO_rawequalObj(const TValue* t1, const TValue* t2) {
  if (ttype(t1) != ttype(t2)) {
    return 0;
  } else {
    switch (ttype(t1)) {
      case LUA_TNIL:
        return 1;
      case LUA_TNUMBER:
        return luai_numeq(nvalue(t1), nvalue(t2));
      case LUA_TBOOLEAN:
        return bvalue(t1) == bvalue(t2);
      case LUA_TLIGHTUSERDATA:
        return pvalue(t1) == pvalue(t2);
      default:
        lua_assert(iscollectable(t1));
        return gcvalue(t1) == gcvalue(t2);
    }
  }
}

// OFFSET: 0x0042F970
// FUNCTION: fn_01398
int luaO_str2d(const char* s, lua_Number* result) {
  char* endptr;
  *result = lua_str2number(s, &endptr);
  if (endptr == s) {
    return 0;
  }
  if (*endptr == 'x' || *endptr == 'X') {
    *result = cast_num(strtoul(s, &endptr, 16));
  }
  if (*endptr == '\0') {
    return 1;
  }
  while (isspace(cast(unsigned char, *endptr))) {
    endptr++;
  }
  if (*endptr != '\0') {
    return 0;
  }
  return 1;
}

// OFFSET: 0x0042F5F0
// FUNCTION: fn_01391
void luaO_chunkid(char* out, const char* source, size_t bufflen) {
  if (*source == '=') {
    strncpy(out, source + 1, bufflen);
    out[bufflen - 1] = '\0';
  } else {
    if (*source == '@') {
      size_t l;
      source++;
      bufflen -= 8;
      l = strlen(source);
      strcpy(out, "");
      if (l > bufflen) {
        source += (l - bufflen);
        strcat(out, "...");
      }
      strcat(out, source);
    } else {
      size_t len = strcspn(source, "\n\r");
      bufflen -= 17;
      if (len > bufflen) {
        len = bufflen;
      }
      strcpy(out, "[string \"");
      if (source[len] != '\0') {
        strncat(out, source, len);
        strcat(out, "...");
      } else {
        strcat(out, source);
      }
      strcat(out, "\"]");
    }
  }
}
