#include <math.h>
#include <stdlib.h>
#include "lua.h"
#include "lauxlib.h"

#define PI 3.14159265358979323846
#define RADIANS_PER_DEGREE (PI / 180.0)

extern lua_Number luaL_checknumber(lua_State* L, int narg);
extern lua_Integer luaL_checkinteger(lua_State* L, int narg);

// OFFSET: 0x0043989E
// FUNCTION: fn_01708
static int math_abs(lua_State* L) {
  lua_pushnumber(L, fabs(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x004398C6
// FUNCTION: fn_01709
static int math_sin(lua_State* L) {
  lua_pushnumber(L, sin(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x004398EE
// FUNCTION: fn_01710
static int math_sinh(lua_State* L) {
  lua_pushnumber(L, sinh(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439916
// FUNCTION: fn_01711
static int math_cos(lua_State* L) {
  lua_pushnumber(L, cos(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x0043993E
// FUNCTION: fn_01712
static int math_cosh(lua_State* L) {
  lua_pushnumber(L, cosh(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439966
// FUNCTION: fn_01713
static int math_tan(lua_State* L) {
  lua_pushnumber(L, tan(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x0043998E
// FUNCTION: fn_01714
static int math_tanh(lua_State* L) {
  lua_pushnumber(L, tanh(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x004399B6
// FUNCTION: fn_01715
static int math_asin(lua_State* L) {
  lua_pushnumber(L, asin(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x004399DE
// FUNCTION: fn_01716
static int math_acos(lua_State* L) {
  lua_pushnumber(L, acos(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439A06
// FUNCTION: fn_01717
static int math_atan(lua_State* L) {
  lua_pushnumber(L, atan(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439A2E
// FUNCTION: fn_01718
static int math_atan2(lua_State* L) {
  lua_pushnumber(L, atan2(luaL_checknumber(L, 1), luaL_checknumber(L, 2)));
  return 1;
}

// OFFSET: 0x00439A65
// FUNCTION: fn_01719
static int math_ceil(lua_State* L) {
  lua_pushnumber(L, ceil(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439A8D
// FUNCTION: fn_01720
static int math_floor(lua_State* L) {
  lua_pushnumber(L, floor(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439AB5
// FUNCTION: fn_01721
static int math_fmod(lua_State* L) {
  lua_pushnumber(L, fmod(luaL_checknumber(L, 1), luaL_checknumber(L, 2)));
  return 1;
}

// OFFSET: 0x00439AEC
// FUNCTION: fn_01722
static int math_modf(lua_State* L) {
  lua_Number integral;
  lua_Number fraction = modf(luaL_checknumber(L, 1), &integral);
  lua_pushnumber(L, integral);
  lua_pushnumber(L, fraction);
  return 2;
}

// OFFSET: 0x00439B3B
// FUNCTION: fn_01723
static int math_sqrt(lua_State* L) {
  lua_pushnumber(L, sqrt(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439B63
// FUNCTION: fn_01724
static int math_pow(lua_State* L) {
  lua_pushnumber(L, pow(luaL_checknumber(L, 1), luaL_checknumber(L, 2)));
  return 1;
}

// OFFSET: 0x00439B9A
// FUNCTION: fn_01725
static int math_log(lua_State* L) {
  lua_pushnumber(L, log(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439BC2
// FUNCTION: fn_01726
static int math_log10(lua_State* L) {
  lua_pushnumber(L, log10(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439BEA
// FUNCTION: fn_01727
static int math_exp(lua_State* L) {
  lua_pushnumber(L, exp(luaL_checknumber(L, 1)));
  return 1;
}

// OFFSET: 0x00439C12
// FUNCTION: fn_01728
static int math_deg(lua_State* L) {
  lua_pushnumber(L, luaL_checknumber(L, 1) / RADIANS_PER_DEGREE);
  return 1;
}

// OFFSET: 0x00439C38
// FUNCTION: fn_01729
static int math_rad(lua_State* L) {
  lua_pushnumber(L, luaL_checknumber(L, 1) * RADIANS_PER_DEGREE);
  return 1;
}

// OFFSET: 0x00439C5E
// FUNCTION: fn_01730
static int math_frexp(lua_State* L) {
  int exponent;
  lua_pushnumber(L, frexp(luaL_checknumber(L, 1), &exponent));
  lua_pushinteger(L, exponent);
  return 2;
}

// OFFSET: 0x00439C97
// FUNCTION: fn_01731
static int math_ldexp(lua_State* L) {
  lua_pushnumber(L, ldexp(luaL_checknumber(L, 1), luaL_checkinteger(L, 2)));
  return 1;
}

// OFFSET: 0x00439CCD
// FUNCTION: fn_01732
static int math_min(lua_State* L) {
  int count = lua_gettop(L);
  lua_Number result = luaL_checknumber(L, 1);
  int i;

  for (i = 2; i <= count; ++i) {
    lua_Number value = luaL_checknumber(L, i);
    if (value < result) {
      result = value;
    }
  }
  lua_pushnumber(L, result);
  return 1;
}

// OFFSET: 0x00439D3B
// FUNCTION: fn_01733
static int math_max(lua_State* L) {
  int count = lua_gettop(L);
  lua_Number result = luaL_checknumber(L, 1);
  int i;

  for (i = 2; i <= count; ++i) {
    lua_Number value = luaL_checknumber(L, i);
    if (value > result) {
      result = value;
    }
  }
  lua_pushnumber(L, result);
  return 1;
}

// OFFSET: 0x00439DA9
// FUNCTION: fn_01734
static int math_random(lua_State* L) {
  lua_Number r = (lua_Number)(rand() % RAND_MAX) / RAND_MAX;

  switch (lua_gettop(L)) {
    case 0:
      lua_pushnumber(L, r);
      break;
    case 1: {
      int upper = luaL_checkinteger(L, 1);
      if (upper < 1) {
        luaL_argerror(L, 1, "interval is empty");
      }
      lua_pushnumber(L, floor(r * upper) + 1);
      break;
    }
    case 2: {
      int lower = luaL_checkinteger(L, 1);
      int upper = luaL_checkinteger(L, 2);
      if (lower > upper) {
        luaL_argerror(L, 2, "interval is empty");
      }
      lua_pushnumber(L, floor(r * (upper - lower + 1)) + lower);
      break;
    }
    default:
      return luaL_error(L, "wrong number of arguments");
  }
  return 1;
}

// OFFSET: 0x00439EBF
// FUNCTION: fn_01735
static int math_randomseed(lua_State* L) {
  srand(luaL_checkinteger(L, 1));
  return 0;
}

// GLOBAL: gl_00185
static const luaL_Reg mathlib[] = {
  {"abs", math_abs},
  {"acos", math_acos},
  {"asin", math_asin},
  {"atan2", math_atan2},
  {"atan", math_atan},
  {"ceil", math_ceil},
  {"cosh", math_cosh},
  {"cos", math_cos},
  {"deg", math_deg},
  {"exp", math_exp},
  {"floor", math_floor},
  {"fmod", math_fmod},
  {"frexp", math_frexp},
  {"ldexp", math_ldexp},
  {"log10", math_log10},
  {"log", math_log},
  {"max", math_max},
  {"min", math_min},
  {"modf", math_modf},
  {"pow", math_pow},
  {"rad", math_rad},
  {"random", math_random},
  {"randomseed", math_randomseed},
  {"sinh", math_sinh},
  {"sin", math_sin},
  {"sqrt", math_sqrt},
  {"tanh", math_tanh},
  {"tan", math_tan},
  {NULL, NULL}
};

// OFFSET: 0x00439ED9
// FUNCTION: fn_01736
LUALIB_API int luaopen_math(lua_State* L) {
  luaL_register(L, "math", mathlib);
  lua_pushnumber(L, PI);
  lua_setfield(L, -2, "pi");
  lua_pushnumber(L, HUGE_VAL);
  lua_setfield(L, -2, "huge");
  lua_getfield(L, -1, "fmod");
  lua_setfield(L, -2, "mod");
  return 1;
}
