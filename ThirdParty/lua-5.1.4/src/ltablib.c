#include "lua.h"
#include "lauxlib.h"

// GLOBAL: gl_00194
static char empty_separator;
// GLOBAL: gl_00195
static char empty_message;

extern void fn_01151(lua_State* L, int nargs, int nresults);
extern int fn_01168(lua_State* L, int idx1, int idx2);
extern int fn_01172(lua_State* L, int idx);
extern size_t fn_01173(lua_State* L, int idx);
extern void fn_01191(lua_State* L, int idx, int n);
extern void fn_01220(luaL_Buffer* B, const char* s, size_t l);
extern void fn_01222(luaL_Buffer* B);
extern lua_Integer fn_01227(lua_State* L, int narg);
extern void fn_01231(lua_State* L, int space, const char* msg);
extern void fn_01232(lua_State* L, int narg, int t);
extern int fn_01234(lua_State* L, const char* fmt, ...);
extern lua_Integer fn_01243(lua_State* L, int narg, lua_Integer def);
extern const char* fn_01244(lua_State* L, int narg, const char* def, size_t* len);
extern void fn_01247(luaL_Buffer* B);
extern void fn_01248(lua_State* L, const char* libname, const luaL_Reg* l);

#define aux_getn(L, n) (fn_01232(L, n, LUA_TTABLE), (int)fn_01173(L, n))
#define lua_pop(L, n) lua_settop(L, -(n) - 1)

// OFFSET: 0x00436635
// FUNCTION: fn_01602
int foreachi(lua_State* L) {
  int i;
  int n = aux_getn(L, 1);
  fn_01232(L, 2, LUA_TFUNCTION);
  for (i = 1; i <= n; i++) {
    lua_pushvalue(L, 2);
    lua_pushinteger(L, i);
    lua_rawgeti(L, 1, i);
    fn_01151(L, 2, 1);
    if (lua_type(L, -1) != LUA_TNIL) {
      return 1;
    }
    lua_pop(L, 1);
  }
  return 0;
}

// OFFSET: 0x004366B2
// FUNCTION: fn_01603
int foreach(lua_State* L) {
  fn_01232(L, 1, LUA_TTABLE);
  fn_01232(L, 2, LUA_TFUNCTION);
  lua_pushnil(L);
  while (fn_01172(L, 1)) {
    lua_pushvalue(L, 2);
    lua_pushvalue(L, -3);
    lua_pushvalue(L, -3);
    fn_01151(L, 2, 1);
    if (lua_type(L, -1) != LUA_TNIL) {
      return 1;
    }
    lua_pop(L, 2);
  }
  return 0;
}

// OFFSET: 0x00436730
// FUNCTION: fn_01604
int maxn(lua_State* L) {
  lua_Number max = 0;
  fn_01232(L, 1, LUA_TTABLE);
  lua_pushnil(L);
  while (fn_01172(L, 1)) {
    lua_pop(L, 1);
    if (lua_type(L, -1) == LUA_TNUMBER) {
      lua_Number key = lua_tonumber(L, -1);
      if (key > max) {
        max = key;
      }
    }
  }
  lua_pushnumber(L, max);
  return 1;
}

// OFFSET: 0x004367BC
// FUNCTION: fn_01605
int getn(lua_State* L) {
  lua_pushinteger(L, aux_getn(L, 1));
  return 1;
}

// OFFSET: 0x004367E6
// FUNCTION: fn_01606
int setn(lua_State* L) {
  fn_01232(L, 1, LUA_TTABLE);
  fn_01234(L, "'setn' is obsolete");
  lua_pushvalue(L, 1);
  return 1;
}

// OFFSET: 0x00436814
// FUNCTION: fn_01607
int tinsert(lua_State* L) {
  int end = aux_getn(L, 1) + 1;
  int pos;
  switch (lua_gettop(L)) {
    case 2:
      pos = end;
      break;
    case 3: {
      int i;
      pos = fn_01227(L, 2);
      if (pos > end) {
        end = pos;
      }
      for (i = end; i > pos; i--) {
        lua_rawgeti(L, 1, i - 1);
        fn_01191(L, 1, i);
      }
      break;
    }
    default:
      return fn_01234(L, "wrong number of arguments to 'insert'");
  }
  fn_01191(L, 1, pos);
  return 0;
}

// OFFSET: 0x004368A4
// FUNCTION: fn_01608
int tremove(lua_State* L) {
  int end = aux_getn(L, 1);
  int pos = fn_01243(L, 2, end);
  if (pos < 1 || pos > end) {
    return 0;
  }
  lua_rawgeti(L, 1, pos);
  for (; pos < end; pos++) {
    lua_rawgeti(L, 1, pos + 1);
    fn_01191(L, 1, pos);
  }
  lua_pushnil(L);
  fn_01191(L, 1, end);
  return 1;
}

// OFFSET: 0x00436A67
// FUNCTION: fn_01611
void addfield(lua_State* L, luaL_Buffer* B, int i) {
  lua_rawgeti(L, 1, i);
  if (!lua_isstring(L, -1)) {
    fn_01234(L, "invalid value (%s) at index %d in table for 'concat'", lua_typename(L, lua_type(L, -1)), i);
  }
  fn_01222(B);
}

// OFFSET: 0x00436929
// FUNCTION: fn_01609
int tconcat(lua_State* L) {
  luaL_Buffer b;
  size_t len;
  const char* sep = fn_01244(L, 2, &empty_separator, &len);
  int i, last;
  fn_01232(L, 1, LUA_TTABLE);
  i = fn_01243(L, 3, 1);
  last = lua_type(L, 4) <= LUA_TNIL ? (int)fn_01173(L, 1) : fn_01227(L, 4);
  luaL_buffinit(L, &b);
  for (; i < last; i++) {
    addfield(L, &b, i);
    fn_01220(&b, sep, len);
  }
  if (i == last) {
    addfield(L, &b, i);
  }
  fn_01247(&b);
  return 1;
}

// OFFSET: 0x00436D36
// FUNCTION: fn_01614
void set2(lua_State* L, int i, int j) {
  fn_01191(L, 1, i);
  fn_01191(L, 1, j);
}

// OFFSET: 0x00436D58
// FUNCTION: fn_01615
int sort_comp(lua_State* L, int a, int b) {
  if (lua_type(L, 2) != LUA_TNIL) {
    int result;
    lua_pushvalue(L, 2);
    lua_pushvalue(L, a - 1);
    lua_pushvalue(L, b - 2);
    fn_01151(L, 2, 1);
    result = lua_toboolean(L, -1);
    lua_pop(L, 1);
    return result;
  }
  return fn_01168(L, a, b);
}

// OFFSET: 0x00436AB8
// FUNCTION: fn_01612
void auxsort(lua_State* L, int l, int u) {
  while (l < u) {
    int i, j;
    lua_rawgeti(L, 1, l);
    lua_rawgeti(L, 1, u);
    if (sort_comp(L, -1, -2)) {
      set2(L, l, u);
    } else {
      lua_pop(L, 2);
    }
    if (u - l == 1) {
      break;
    }

    i = (l + u) / 2;
    lua_rawgeti(L, 1, i);
    lua_rawgeti(L, 1, l);
    if (sort_comp(L, -2, -1)) {
      set2(L, i, l);
    } else {
      lua_pop(L, 1);
      lua_rawgeti(L, 1, u);
      if (sort_comp(L, -1, -2)) {
        set2(L, i, u);
      } else {
        lua_pop(L, 2);
      }
    }
    if (u - l == 2) {
      break;
    }

    lua_rawgeti(L, 1, i);
    lua_pushvalue(L, -1);
    lua_rawgeti(L, 1, u - 1);
    set2(L, i, u - 1);
    i = l;
    j = u - 1;
    for (;;) {
      while (lua_rawgeti(L, 1, ++i), sort_comp(L, -1, -2)) {
        if (i > u) {
          fn_01234(L, "invalid order function for sorting");
        }
        lua_pop(L, 1);
      }
      while (lua_rawgeti(L, 1, --j), sort_comp(L, -3, -1)) {
        if (j < l) {
          fn_01234(L, "invalid order function for sorting");
        }
        lua_pop(L, 1);
      }
      if (j < i) {
        lua_pop(L, 3);
        break;
      }
      set2(L, i, j);
    }
    lua_rawgeti(L, 1, u - 1);
    lua_rawgeti(L, 1, i);
    set2(L, u - 1, i);

    if (i - l < u - i) {
      j = l;
      i--;
      l = i + 2;
    } else {
      j = i + 1;
      i = u;
      u = j - 2;
    }
    auxsort(L, j, i);
  }
}

// OFFSET: 0x00436A08
// FUNCTION: fn_01610
int sort(lua_State* L) {
  int n = aux_getn(L, 1);
  fn_01231(L, 40, &empty_message);
  if (lua_type(L, 2) > LUA_TNIL) {
    fn_01232(L, 2, LUA_TFUNCTION);
  }
  lua_settop(L, 2);
  auxsort(L, 1, n);
  return 0;
}

// GLOBAL: gl_00143
static const luaL_Reg tab_funcs[] = {
  {"concat", tconcat},
  {"foreach", foreach},
  {"foreachi", foreachi},
  {"getn", getn},
  {"maxn", maxn},
  {"insert", tinsert},
  {"remove", tremove},
  {"setn", setn},
  {"sort", sort},
  {NULL, NULL}
};

// OFFSET: 0x00436D19
// FUNCTION: fn_01613
int luaopen_table(lua_State* L) {
  fn_01248(L, "table", tab_funcs);
  return 1;
}
