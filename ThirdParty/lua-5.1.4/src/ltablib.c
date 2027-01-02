#include "lua.h"
#include "lauxlib.h"

// GLOBAL: gl_00194
static char empty_separator;
// GLOBAL: gl_00195
static char empty_message;

extern lua_Integer luaL_checkinteger(lua_State* L, int narg);

#define aux_getn(L, n) (luaL_checktype(L, n, LUA_TTABLE), (int)lua_objlen(L, n))
#define lua_pop(L, n) lua_settop(L, -(n) - 1)

// OFFSET: 0x00436635
// FUNCTION: fn_01602
int foreachi(lua_State* L) {
  int i;
  int n = aux_getn(L, 1);
  luaL_checktype(L, 2, LUA_TFUNCTION);
  for (i = 1; i <= n; i++) {
    lua_pushvalue(L, 2);
    lua_pushinteger(L, i);
    lua_rawgeti(L, 1, i);
    lua_call(L, 2, 1);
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
  luaL_checktype(L, 1, LUA_TTABLE);
  luaL_checktype(L, 2, LUA_TFUNCTION);
  lua_pushnil(L);
  while (lua_next(L, 1)) {
    lua_pushvalue(L, 2);
    lua_pushvalue(L, -3);
    lua_pushvalue(L, -3);
    lua_call(L, 2, 1);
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
  luaL_checktype(L, 1, LUA_TTABLE);
  lua_pushnil(L);
  while (lua_next(L, 1)) {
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
  luaL_checktype(L, 1, LUA_TTABLE);
  luaL_error(L, "'setn' is obsolete");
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
      pos = luaL_checkinteger(L, 2);
      if (pos > end) {
        end = pos;
      }
      for (i = end; i > pos; i--) {
        lua_rawgeti(L, 1, i - 1);
        lua_rawseti(L, 1, i);
      }
      break;
    }
    default:
      return luaL_error(L, "wrong number of arguments to 'insert'");
  }
  lua_rawseti(L, 1, pos);
  return 0;
}

// OFFSET: 0x004368A4
// FUNCTION: fn_01608
int tremove(lua_State* L) {
  int end = aux_getn(L, 1);
  int pos = luaL_optinteger(L, 2, end);
  if (pos < 1 || pos > end) {
    return 0;
  }
  lua_rawgeti(L, 1, pos);
  for (; pos < end; pos++) {
    lua_rawgeti(L, 1, pos + 1);
    lua_rawseti(L, 1, pos);
  }
  lua_pushnil(L);
  lua_rawseti(L, 1, end);
  return 1;
}

// OFFSET: 0x00436A67
// FUNCTION: fn_01611
void addfield(lua_State* L, luaL_Buffer* B, int i) {
  lua_rawgeti(L, 1, i);
  if (!lua_isstring(L, -1)) {
    luaL_error(L, "invalid value (%s) at index %d in table for 'concat'", lua_typename(L, lua_type(L, -1)), i);
  }
  luaL_addvalue(B);
}

// OFFSET: 0x00436929
// FUNCTION: fn_01609
int tconcat(lua_State* L) {
  luaL_Buffer b;
  size_t len;
  const char* sep = luaL_optlstring(L, 2, &empty_separator, &len);
  int i, last;
  luaL_checktype(L, 1, LUA_TTABLE);
  i = luaL_optinteger(L, 3, 1);
  last = lua_type(L, 4) <= LUA_TNIL ? (int)lua_objlen(L, 1) : luaL_checkinteger(L, 4);
  luaL_buffinit(L, &b);
  for (; i < last; i++) {
    addfield(L, &b, i);
    luaL_addlstring(&b, sep, len);
  }
  if (i == last) {
    addfield(L, &b, i);
  }
  luaL_pushresult(&b);
  return 1;
}

// OFFSET: 0x00436D36
// FUNCTION: fn_01614
void set2(lua_State* L, int i, int j) {
  lua_rawseti(L, 1, i);
  lua_rawseti(L, 1, j);
}

// OFFSET: 0x00436D58
// FUNCTION: fn_01615
int sort_comp(lua_State* L, int a, int b) {
  if (lua_type(L, 2) != LUA_TNIL) {
    int result;
    lua_pushvalue(L, 2);
    lua_pushvalue(L, a - 1);
    lua_pushvalue(L, b - 2);
    lua_call(L, 2, 1);
    result = lua_toboolean(L, -1);
    lua_pop(L, 1);
    return result;
  }
  return lua_lessthan(L, a, b);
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
          luaL_error(L, "invalid order function for sorting");
        }
        lua_pop(L, 1);
      }
      while (lua_rawgeti(L, 1, --j), sort_comp(L, -3, -1)) {
        if (j < l) {
          luaL_error(L, "invalid order function for sorting");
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
  luaL_checkstack(L, 40, &empty_message);
  if (lua_type(L, 2) > LUA_TNIL) {
    luaL_checktype(L, 2, LUA_TFUNCTION);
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
  luaL_register(L, "table", tab_funcs);
  return 1;
}
