#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lua.h"
#include "lauxlib.h"

#define LUA_POF "luaopen_"
#define LUA_OFSEP "_"
#define LIBPREFIX "LOADLIB: "
#define LIB_FAIL "open"

#define ERRLIB 1
#define ERRFUNC 2

#define LUA_LOADLIBNAME "package"
#define LUA_PATH "LUA_PATH"
#define LUA_CPATH "LUA_CPATH"
#define LUA_DIRSEP "\\"
#define LUA_PATHSEP ";"
#define LUA_PATH_MARK "?"
#define LUA_EXECDIR "!"
#define LUA_IGMARK "-"
#define LUA_LDIR "!\\lua\\"
#define LUA_CDIR "!\\"
#define LUA_PATH_DEFAULT ".\\?.lua;" LUA_LDIR "?.lua;" LUA_LDIR "?\\init.lua;" LUA_CDIR "?.lua;" LUA_CDIR "?\\init.lua"
#define LUA_CPATH_DEFAULT ".\\?.dll;" LUA_CDIR "?.dll;" LUA_CDIR "loadall.dll"
#define AUXMARK "\1"

#define lua_pop(L, n) lua_settop(L, -(n) - 1)
#define lua_newtable(L) lua_createtable(L, 0, 0)
#define lua_isnil(L, n) (lua_type(L, (n)) == LUA_TNIL)
#define lua_istable(L, n) (lua_type(L, (n)) == LUA_TTABLE)
#define lua_isfunction(L, n) (lua_type(L, (n)) == LUA_TFUNCTION)
#define lua_pushcfunction(L, f) lua_pushcclosure(L, (f), 0)
#define lua_pushliteral(L, s) lua_pushlstring(L, s, (sizeof(s) / sizeof(char)) - 1)
#define lua_tostring(L, i) lua_tolstring(L, (i), NULL)
#define luaL_checkstring(L, n) (luaL_checklstring(L, (n), NULL))
#define luaL_getmetatable(L, n) (lua_getfield(L, LUA_REGISTRYINDEX, (n)))

#define sentinel ((void*)&sentinel_)

extern void lua_replace(lua_State* L, int idx);
extern const char* luaL_checklstring(lua_State* L, int narg, size_t* len);
extern int lua_getinfo(lua_State* L, const char* what, lua_Debug* ar);
LUALIB_API const char* luaL_findtable(lua_State* L, int idx, const char* fname, int szhint);

// GLOBAL: gl_00226
static char pathSeparator[] = LUA_PATHSEP;
// GLOBAL: gl_00227
static char pathTerminator[] = LUA_PATHSEP;
// GLOBAL: gl_00228
static char ignoreMark[] = LUA_IGMARK;

// GLOBAL: gl_00212
static const int sentinel_ = 0;

// OFFSET: 0x0043B584
// FUNCTION: fn_01778
static void setprogdir(lua_State* L) {
  char buff[MAX_PATH + 1];
  char* lb;
  DWORD nsize = sizeof(buff) / sizeof(char);
  DWORD n = GetModuleFileNameA(NULL, buff, nsize);
  if (n == 0 || n == nsize || (lb = strrchr(buff, '\\')) == NULL) {
    luaL_error(L, "unable to get ModuleFileName");
  } else {
    *lb = '\0';
    luaL_gsub(L, lua_tostring(L, -1), LUA_EXECDIR, buff);
    lua_remove(L, -2);
  }
}

// OFFSET: 0x0043B432
// FUNCTION: fn_01775
static void pusherror(lua_State* L) {
  int error = GetLastError();
  char buffer[128];
  if (FormatMessageA(FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_FROM_SYSTEM, NULL, error, 0, buffer, sizeof(buffer), NULL)) {
    lua_pushstring(L, buffer);
  } else {
    lua_pushfstring(L, "system error %d\n", error);
  }
}

// INLINED
static __forceinline void ll_unloadlib(void* lib) {
  FreeLibrary((HINSTANCE)lib);
}

// INLINED
static __forceinline void* ll_load(lua_State* L, const char* path) {
  HINSTANCE lib = LoadLibraryA(path);
  if (lib == NULL) pusherror(L);
  return lib;
}

// INLINED
static __forceinline lua_CFunction ll_sym(lua_State* L, void* lib, const char* sym) {
  lua_CFunction f = (lua_CFunction)GetProcAddress((HINSTANCE)lib, sym);
  if (f == NULL) pusherror(L);
  return f;
}

// OFFSET: 0x0043AFD9
// FUNCTION: fn_01766
static void** ll_register(lua_State* L, const char* path) {
  void** plib;
  lua_pushfstring(L, "%s%s", LIBPREFIX, path);
  lua_gettable(L, LUA_REGISTRYINDEX);
  if (!lua_isnil(L, -1)) {
    plib = (void**)lua_touserdata(L, -1);
  } else {
    lua_pop(L, 1);
    plib = (void**)lua_newuserdata(L, sizeof(const void*));
    *plib = NULL;
    luaL_getmetatable(L, "_LOADLIB");
    lua_setmetatable(L, -2);
    lua_pushfstring(L, "%s%s", LIBPREFIX, path);
    lua_pushvalue(L, -2);
    lua_settable(L, LUA_REGISTRYINDEX);
  }
  return plib;
}

// OFFSET: 0x0043AF3F
// FUNCTION: fn_01764
static int gctm(lua_State* L) {
  void** lib = (void**)luaL_checkudata(L, 1, "_LOADLIB");
  if (*lib) ll_unloadlib(*lib);
  *lib = NULL;
  return 0;
}

// OFFSET: 0x0043AF6C
// FUNCTION: fn_01765
static int ll_loadfunc(lua_State* L, const char* path, const char* sym) {
  void** reg = ll_register(L, path);
  if (*reg == NULL) *reg = ll_load(L, path);
  if (*reg == NULL) {
    return ERRLIB;
  } else {
    lua_CFunction f = ll_sym(L, *reg, sym);
    if (f == NULL) return ERRFUNC;
    lua_pushcfunction(L, f);
    return 0;
  }
}

// OFFSET: 0x0043AAC2
// FUNCTION: fn_01759
static int ll_loadlib(lua_State* L) {
  const char* path = luaL_checkstring(L, 1);
  const char* init = luaL_checkstring(L, 2);
  int stat = ll_loadfunc(L, path, init);
  if (stat == 0) {
    return 1;
  } else {
    lua_pushnil(L);
    lua_insert(L, -2);
    lua_pushstring(L, (stat == ERRLIB) ? LIB_FAIL : "init");
    return 3;
  }
}

// INLINED
static __forceinline int readable(const char* filename) {
  FILE* f = fopen(filename, "r");
  if (f == NULL) return 0;
  fclose(f);
  return 1;
}

// INLINED
static __forceinline const char* pushnexttemplate(lua_State* L, const char* path) {
  const char* l;
  while (*path == *pathSeparator) path++;
  if (*path == '\0') return NULL;
  l = strchr(path, *pathTerminator);
  if (l == NULL) l = path + strlen(path);
  lua_pushlstring(L, path, l - path);
  return l;
}

// OFFSET: 0x0043AE21
// FUNCTION: fn_01763
static const char* findfile(lua_State* L, const char* name, const char* pname) {
  const char* path;
  name = luaL_gsub(L, name, ".", LUA_DIRSEP);
  lua_getfield(L, LUA_ENVIRONINDEX, pname);
  path = lua_tostring(L, -1);
  if (path == NULL) {
    luaL_error(L, "'package.%s' must be a string", pname);
  }
  // GLOBAL: gl_00234
  static char empty_path_message[1];
  lua_pushliteral(L, empty_path_message);
  while ((path = pushnexttemplate(L, path)) != NULL) {
    const char* filename;
    filename = luaL_gsub(L, lua_tostring(L, -1), LUA_PATH_MARK, name);
    lua_remove(L, -2);
    if (readable(filename)) return filename;
    lua_pushfstring(L, "\n\tno file '%s'", filename);
    lua_remove(L, -2);
    lua_concat(L, 2);
  }
  return NULL;
}

// OFFSET: 0x0043B209
// FUNCTION: fn_01771
static void loaderror(lua_State* L, const char* filename) {
  luaL_error(L, "error loading module '%s' from file '%s':\n\t%s", lua_tostring(L, 1), filename, lua_tostring(L, -1));
}

// OFFSET: 0x0043B153
// FUNCTION: fn_01769
static int loader_Lua(lua_State* L) {
  const char* filename;
  const char* name = luaL_checkstring(L, 1);
  filename = findfile(L, name, "path");
  if (filename == NULL) return 1;
  if (luaL_loadfile(L, filename) != 0) loaderror(L, filename);
  return 1;
}

// OFFSET: 0x0043B379
// FUNCTION: fn_01773
static const char* mkfuncname(lua_State* L, const char* modname) {
  const char* funcname;
  const char* mark = strchr(modname, *ignoreMark);
  if (mark) modname = mark + 1;
  funcname = luaL_gsub(L, modname, ".", LUA_OFSEP);
  funcname = lua_pushfstring(L, LUA_POF "%s", funcname);
  lua_remove(L, -2);
  return funcname;
}

// OFFSET: 0x0043B073
// FUNCTION: fn_01767
static int loader_C(lua_State* L) {
  const char* funcname;
  const char* name = luaL_checkstring(L, 1);
  const char* filename = findfile(L, name, "cpath");
  if (filename == NULL) return 1;
  funcname = mkfuncname(L, name);
  if (ll_loadfunc(L, filename, funcname) != 0) loaderror(L, filename);
  return 1;
}

// OFFSET: 0x0043B0C4
// FUNCTION: fn_01768
static int loader_Croot(lua_State* L) {
  const char* funcname;
  const char* filename;
  const char* name = luaL_checkstring(L, 1);
  const char* p = strchr(name, '.');
  int stat;
  if (p == NULL) return 0;
  lua_pushlstring(L, name, p - name);
  filename = findfile(L, lua_tostring(L, -1), "cpath");
  if (filename == NULL) return 1;
  funcname = mkfuncname(L, name);
  if ((stat = ll_loadfunc(L, filename, funcname)) != 0) {
    if (stat != ERRFUNC) loaderror(L, filename);
    lua_pushfstring(L, "\n\tno module '%s' in file '%s'", name, filename);
    return 1;
  }
  return 1;
}

// OFFSET: 0x0043B19A
// FUNCTION: fn_01770
static int loader_preload(lua_State* L) {
  const char* name = luaL_checkstring(L, 1);
  lua_getfield(L, LUA_ENVIRONINDEX, "preload");
  if (!lua_istable(L, -1)) {
    luaL_error(L, "'package.preload' must be a table");
  }
  lua_getfield(L, -1, name);
  if (lua_isnil(L, -1)) {
    lua_pushfstring(L, "\n\tno field package.preload['%s']", name);
  }
  return 1;
}

// OFFSET: 0x0043AB23
// FUNCTION: fn_01760
static int ll_require(lua_State* L) {
  const char* name = luaL_checkstring(L, 1);
  int i;
  lua_settop(L, 1);
  lua_getfield(L, LUA_REGISTRYINDEX, "_LOADED");
  lua_getfield(L, 2, name);
  if (lua_toboolean(L, -1)) {
    if (lua_touserdata(L, -1) == sentinel) {
      luaL_error(L, "loop or previous error loading module '%s'", name);
    }
    return 1;
  }
  lua_getfield(L, LUA_ENVIRONINDEX, "loaders");
  if (!lua_istable(L, -1)) {
    luaL_error(L, "'package.loaders' must be a table");
  }
  // GLOBAL: gl_00233
  static char empty_loader_message[1];
  lua_pushliteral(L, empty_loader_message);
  for (i = 1;; i++) {
    lua_rawgeti(L, -2, i);
    if (lua_isnil(L, -1)) {
      luaL_error(L, "module '%s' not found:%s", name, lua_tostring(L, -2));
    }
    lua_pushstring(L, name);
    lua_call(L, 1, 1);
    if (lua_isfunction(L, -1)) {
      break;
    } else if (lua_isstring(L, -1)) {
      lua_concat(L, 2);
    } else {
      lua_pop(L, 1);
    }
  }
  lua_pushlightuserdata(L, sentinel);
  lua_setfield(L, 2, name);
  lua_pushstring(L, name);
  lua_call(L, 1, 1);
  if (!lua_isnil(L, -1)) lua_setfield(L, 2, name);
  lua_getfield(L, 2, name);
  if (lua_touserdata(L, -1) == sentinel) {
    lua_pushboolean(L, 1);
    lua_pushvalue(L, -1);
    lua_setfield(L, 2, name);
  }
  return 1;
}

// OFFSET: 0x0043B4A1
// FUNCTION: fn_01776
static void setfenv(lua_State* L) {
  lua_Debug ar;
  if (lua_getstack(L, 1, &ar) == 0 || lua_getinfo(L, "f", &ar) == 0 || lua_iscfunction(L, -1)) {
    luaL_error(L, "'module' not called from a Lua function");
  }
  lua_pushvalue(L, -2);
  lua_setfenv(L, -2);
  lua_pop(L, 1);
}

// INLINED
static __forceinline void dooptions(lua_State* L, int n) {
  int i;
  for (i = 2; i <= n; i++) {
    lua_pushvalue(L, i);
    lua_pushvalue(L, -2);
    lua_call(L, 1, 0);
  }
}

// OFFSET: 0x0043B3CC
// FUNCTION: fn_01774
static void modinit(lua_State* L, const char* modname) {
  const char* dot;
  lua_pushvalue(L, -1);
  lua_setfield(L, -2, "_M");
  lua_pushstring(L, modname);
  lua_setfield(L, -2, "_NAME");
  dot = strrchr(modname, '.');
  if (dot == NULL) {
    dot = modname;
  } else {
    dot++;
  }
  lua_pushlstring(L, modname, dot - modname);
  lua_setfield(L, -2, "_PACKAGE");
}

// OFFSET: 0x0043ACC4
// FUNCTION: fn_01761
static int ll_module(lua_State* L) {
  const char* modname = luaL_checkstring(L, 1);
  int loaded = lua_gettop(L) + 1;
  lua_getfield(L, LUA_REGISTRYINDEX, "_LOADED");
  lua_getfield(L, loaded, modname);
  if (!lua_istable(L, -1)) {
    lua_pop(L, 1);
    if (luaL_findtable(L, LUA_GLOBALSINDEX, modname, 1) != NULL) {
      return luaL_error(L, "name conflict for module '%s'", modname);
    }
    lua_pushvalue(L, -1);
    lua_setfield(L, loaded, modname);
  }
  lua_getfield(L, -1, "_NAME");
  if (!lua_isnil(L, -1)) {
    lua_pop(L, 1);
  } else {
    lua_pop(L, 1);
    modinit(L, modname);
  }
  lua_pushvalue(L, -1);
  setfenv(L);
  dooptions(L, loaded - 1);
  return 0;
}

// OFFSET: 0x0043ADC5
// FUNCTION: fn_01762
static int ll_seeall(lua_State* L) {
  luaL_checktype(L, 1, LUA_TTABLE);
  if (!lua_getmetatable(L, 1)) {
    lua_createtable(L, 0, 1);
    lua_pushvalue(L, -1);
    lua_setmetatable(L, 1);
  }
  lua_pushvalue(L, LUA_GLOBALSINDEX);
  lua_setfield(L, -2, "__index");
  return 0;
}

// OFFSET: 0x0043B521
// FUNCTION: fn_01777
static void setpath(lua_State* L, const char* fieldname, const char* envname, const char* def) {
  const char* path = getenv(envname);
  if (path == NULL) {
    lua_pushstring(L, def);
  } else {
    path = luaL_gsub(L, path, LUA_PATHSEP LUA_PATHSEP, LUA_PATHSEP AUXMARK LUA_PATHSEP);
    luaL_gsub(L, path, AUXMARK, def);
    lua_remove(L, -2);
  }
  setprogdir(L);
  lua_setfield(L, -2, fieldname);
}

// GLOBAL: gl_00213
static const luaL_Reg pk_funcs[] = {
  {"loadlib", ll_loadlib},
  {"seeall", ll_seeall},
  {NULL, NULL}
};

// GLOBAL: gl_00214
static const luaL_Reg ll_funcs[] = {
  {"module", ll_module},
  {"require", ll_require},
  {NULL, NULL}
};

// GLOBAL: gl_00215
static const lua_CFunction loaders[] = {loader_preload, loader_Lua, loader_C, loader_Croot, NULL};

// OFFSET: 0x0043B241
// FUNCTION: fn_01772
LUALIB_API int luaopen_package(lua_State* L) {
  int i;
  luaL_newmetatable(L, "_LOADLIB");
  lua_pushcfunction(L, gctm);
  lua_setfield(L, -2, "__gc");
  luaL_register(L, LUA_LOADLIBNAME, pk_funcs);
  lua_pushvalue(L, -1);
  lua_replace(L, LUA_ENVIRONINDEX);
  lua_createtable(L, sizeof(loaders) / sizeof(loaders[0]) - 1, 0);
  for (i = 0; loaders[i] != NULL; i++) {
    lua_pushcfunction(L, loaders[i]);
    lua_rawseti(L, -2, i + 1);
  }
  lua_setfield(L, -2, "loaders");
  setpath(L, "path", LUA_PATH, LUA_PATH_DEFAULT);
  setpath(L, "cpath", LUA_CPATH, LUA_CPATH_DEFAULT);
  lua_pushliteral(L, LUA_DIRSEP "\n" LUA_PATHSEP "\n" LUA_PATH_MARK "\n" LUA_EXECDIR "\n" LUA_IGMARK);
  lua_setfield(L, -2, "config");
  luaL_findtable(L, LUA_REGISTRYINDEX, "_LOADED", 2);
  lua_setfield(L, -2, "loaded");
  lua_newtable(L);
  lua_setfield(L, -2, "preload");
  lua_pushvalue(L, LUA_GLOBALSINDEX);
  luaL_register(L, NULL, ll_funcs);
  lua_pop(L, 1);
  return 1;
}
