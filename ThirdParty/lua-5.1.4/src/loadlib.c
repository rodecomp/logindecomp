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
#define lua_newtable(L) fn_01154(L, 0, 0)
#define lua_isnil(L, n) (lua_type(L, (n)) == LUA_TNIL)
#define lua_istable(L, n) (lua_type(L, (n)) == LUA_TTABLE)
#define lua_isfunction(L, n) (lua_type(L, (n)) == LUA_TFUNCTION)
#define lua_pushcfunction(L, f) fn_01176(L, (f), 0)
#define lua_pushliteral(L, s) fn_01180(L, s, (sizeof(s) / sizeof(char)) - 1)
#define lua_tostring(L, i) fn_01205(L, (i), NULL)
#define luaL_checkstring(L, n) (fn_01228(L, (n), NULL))
#define luaL_getmetatable(L, n) (fn_01159(L, LUA_REGISTRYINDEX, (n)))

#define sentinel ((void*)&sentinel_)

extern void fn_01151(lua_State* L, int nargs, int nresults);
extern void fn_01153(lua_State* L, int n);
extern void fn_01154(lua_State* L, int narr, int nrec);
extern void fn_01159(lua_State* L, int idx, const char* k);
extern void fn_01161(lua_State* L, int idx);
extern void* fn_01171(lua_State* L, size_t size);
extern void fn_01176(lua_State* L, lua_CFunction fn, int n);
extern const char* fn_01177(lua_State* L, const char* fmt, ...);
extern void fn_01180(lua_State* L, const char* s, size_t len);
extern void fn_01183(lua_State* L, const char* s);
extern void fn_01191(lua_State* L, int idx, int n);
extern void fn_01193(lua_State* L, int idx);
extern void fn_01195(lua_State* L, int idx, const char* k);
extern void fn_01198(lua_State* L, int idx);
extern const char* fn_01205(lua_State* L, int idx, size_t* len);
extern const char* fn_01228(lua_State* L, int narg, size_t* len);
extern int fn_01234(lua_State* L, const char* fmt, ...);
extern const char* fn_01237(lua_State* L, const char* s, const char* p, const char* r);
extern int fn_01239(lua_State* L, const char* filename);
extern int fn_01438(lua_State* L, const char* what, lua_Debug* ar);
LUALIB_API void luaL_checktype(lua_State* L, int narg, int t);
LUALIB_API void* luaL_checkudata(lua_State* L, int ud, const char* tname);
LUALIB_API const char* luaL_findtable(lua_State* L, int idx, const char* fname, int szhint);
LUALIB_API int luaL_newmetatable(lua_State* L, const char* tname);
LUALIB_API void luaL_register(lua_State* L, const char* libname, const luaL_Reg* l);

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
    fn_01234(L, "unable to get ModuleFileName");
  } else {
    *lb = '\0';
    fn_01237(L, lua_tostring(L, -1), LUA_EXECDIR, buff);
    lua_remove(L, -2);
  }
}

// OFFSET: 0x0043B432
// FUNCTION: fn_01775
static void pusherror(lua_State* L) {
  int error = GetLastError();
  char buffer[128];
  if (FormatMessageA(FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_FROM_SYSTEM, NULL, error, 0, buffer, sizeof(buffer), NULL)) {
    fn_01183(L, buffer);
  } else {
    fn_01177(L, "system error %d\n", error);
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
  fn_01177(L, "%s%s", LIBPREFIX, path);
  fn_01161(L, LUA_REGISTRYINDEX);
  if (!lua_isnil(L, -1)) {
    plib = (void**)lua_touserdata(L, -1);
  } else {
    lua_pop(L, 1);
    plib = (void**)fn_01171(L, sizeof(const void*));
    *plib = NULL;
    luaL_getmetatable(L, "_LOADLIB");
    lua_setmetatable(L, -2);
    fn_01177(L, "%s%s", LIBPREFIX, path);
    lua_pushvalue(L, -2);
    fn_01198(L, LUA_REGISTRYINDEX);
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
    fn_01183(L, (stat == ERRLIB) ? LIB_FAIL : "init");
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
  fn_01180(L, path, l - path);
  return l;
}

// OFFSET: 0x0043AE21
// FUNCTION: fn_01763
static const char* findfile(lua_State* L, const char* name, const char* pname) {
  const char* path;
  name = fn_01237(L, name, ".", LUA_DIRSEP);
  fn_01159(L, LUA_ENVIRONINDEX, pname);
  path = lua_tostring(L, -1);
  if (path == NULL) {
    fn_01234(L, "'package.%s' must be a string", pname);
  }
  // GLOBAL: gl_00234
  static char empty_path_message[1];
  lua_pushliteral(L, empty_path_message);
  while ((path = pushnexttemplate(L, path)) != NULL) {
    const char* filename;
    filename = fn_01237(L, lua_tostring(L, -1), LUA_PATH_MARK, name);
    lua_remove(L, -2);
    if (readable(filename)) return filename;
    fn_01177(L, "\n\tno file '%s'", filename);
    lua_remove(L, -2);
    fn_01153(L, 2);
  }
  return NULL;
}

// OFFSET: 0x0043B209
// FUNCTION: fn_01771
static void loaderror(lua_State* L, const char* filename) {
  fn_01234(L, "error loading module '%s' from file '%s':\n\t%s", lua_tostring(L, 1), filename, lua_tostring(L, -1));
}

// OFFSET: 0x0043B153
// FUNCTION: fn_01769
static int loader_Lua(lua_State* L) {
  const char* filename;
  const char* name = luaL_checkstring(L, 1);
  filename = findfile(L, name, "path");
  if (filename == NULL) return 1;
  if (fn_01239(L, filename) != 0) loaderror(L, filename);
  return 1;
}

// OFFSET: 0x0043B379
// FUNCTION: fn_01773
static const char* mkfuncname(lua_State* L, const char* modname) {
  const char* funcname;
  const char* mark = strchr(modname, *ignoreMark);
  if (mark) modname = mark + 1;
  funcname = fn_01237(L, modname, ".", LUA_OFSEP);
  funcname = fn_01177(L, LUA_POF "%s", funcname);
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
  fn_01180(L, name, p - name);
  filename = findfile(L, lua_tostring(L, -1), "cpath");
  if (filename == NULL) return 1;
  funcname = mkfuncname(L, name);
  if ((stat = ll_loadfunc(L, filename, funcname)) != 0) {
    if (stat != ERRFUNC) loaderror(L, filename);
    fn_01177(L, "\n\tno module '%s' in file '%s'", name, filename);
    return 1;
  }
  return 1;
}

// OFFSET: 0x0043B19A
// FUNCTION: fn_01770
static int loader_preload(lua_State* L) {
  const char* name = luaL_checkstring(L, 1);
  fn_01159(L, LUA_ENVIRONINDEX, "preload");
  if (!lua_istable(L, -1)) {
    fn_01234(L, "'package.preload' must be a table");
  }
  fn_01159(L, -1, name);
  if (lua_isnil(L, -1)) {
    fn_01177(L, "\n\tno field package.preload['%s']", name);
  }
  return 1;
}

// OFFSET: 0x0043AB23
// FUNCTION: fn_01760
static int ll_require(lua_State* L) {
  const char* name = luaL_checkstring(L, 1);
  int i;
  lua_settop(L, 1);
  fn_01159(L, LUA_REGISTRYINDEX, "_LOADED");
  fn_01159(L, 2, name);
  if (lua_toboolean(L, -1)) {
    if (lua_touserdata(L, -1) == sentinel) {
      fn_01234(L, "loop or previous error loading module '%s'", name);
    }
    return 1;
  }
  fn_01159(L, LUA_ENVIRONINDEX, "loaders");
  if (!lua_istable(L, -1)) {
    fn_01234(L, "'package.loaders' must be a table");
  }
  // GLOBAL: gl_00233
  static char empty_loader_message[1];
  lua_pushliteral(L, empty_loader_message);
  for (i = 1;; i++) {
    lua_rawgeti(L, -2, i);
    if (lua_isnil(L, -1)) {
      fn_01234(L, "module '%s' not found:%s", name, lua_tostring(L, -2));
    }
    fn_01183(L, name);
    fn_01151(L, 1, 1);
    if (lua_isfunction(L, -1)) {
      break;
    } else if (lua_isstring(L, -1)) {
      fn_01153(L, 2);
    } else {
      lua_pop(L, 1);
    }
  }
  lua_pushlightuserdata(L, sentinel);
  fn_01195(L, 2, name);
  fn_01183(L, name);
  fn_01151(L, 1, 1);
  if (!lua_isnil(L, -1)) fn_01195(L, 2, name);
  fn_01159(L, 2, name);
  if (lua_touserdata(L, -1) == sentinel) {
    lua_pushboolean(L, 1);
    lua_pushvalue(L, -1);
    fn_01195(L, 2, name);
  }
  return 1;
}

// OFFSET: 0x0043B4A1
// FUNCTION: fn_01776
static void setfenv(lua_State* L) {
  lua_Debug ar;
  if (lua_getstack(L, 1, &ar) == 0 || fn_01438(L, "f", &ar) == 0 || lua_iscfunction(L, -1)) {
    fn_01234(L, "'module' not called from a Lua function");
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
    fn_01151(L, 1, 0);
  }
}

// OFFSET: 0x0043B3CC
// FUNCTION: fn_01774
static void modinit(lua_State* L, const char* modname) {
  const char* dot;
  lua_pushvalue(L, -1);
  fn_01195(L, -2, "_M");
  fn_01183(L, modname);
  fn_01195(L, -2, "_NAME");
  dot = strrchr(modname, '.');
  if (dot == NULL) {
    dot = modname;
  } else {
    dot++;
  }
  fn_01180(L, modname, dot - modname);
  fn_01195(L, -2, "_PACKAGE");
}

// OFFSET: 0x0043ACC4
// FUNCTION: fn_01761
static int ll_module(lua_State* L) {
  const char* modname = luaL_checkstring(L, 1);
  int loaded = lua_gettop(L) + 1;
  fn_01159(L, LUA_REGISTRYINDEX, "_LOADED");
  fn_01159(L, loaded, modname);
  if (!lua_istable(L, -1)) {
    lua_pop(L, 1);
    if (luaL_findtable(L, LUA_GLOBALSINDEX, modname, 1) != NULL) {
      return fn_01234(L, "name conflict for module '%s'", modname);
    }
    lua_pushvalue(L, -1);
    fn_01195(L, loaded, modname);
  }
  fn_01159(L, -1, "_NAME");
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
    fn_01154(L, 0, 1);
    lua_pushvalue(L, -1);
    lua_setmetatable(L, 1);
  }
  lua_pushvalue(L, LUA_GLOBALSINDEX);
  fn_01195(L, -2, "__index");
  return 0;
}

// OFFSET: 0x0043B521
// FUNCTION: fn_01777
static void setpath(lua_State* L, const char* fieldname, const char* envname, const char* def) {
  const char* path = getenv(envname);
  if (path == NULL) {
    fn_01183(L, def);
  } else {
    path = fn_01237(L, path, LUA_PATHSEP LUA_PATHSEP, LUA_PATHSEP AUXMARK LUA_PATHSEP);
    fn_01237(L, path, AUXMARK, def);
    lua_remove(L, -2);
  }
  setprogdir(L);
  fn_01195(L, -2, fieldname);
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
  fn_01195(L, -2, "__gc");
  luaL_register(L, LUA_LOADLIBNAME, pk_funcs);
  lua_pushvalue(L, -1);
  fn_01193(L, LUA_ENVIRONINDEX);
  fn_01154(L, sizeof(loaders) / sizeof(loaders[0]) - 1, 0);
  for (i = 0; loaders[i] != NULL; i++) {
    lua_pushcfunction(L, loaders[i]);
    fn_01191(L, -2, i + 1);
  }
  fn_01195(L, -2, "loaders");
  setpath(L, "path", LUA_PATH, LUA_PATH_DEFAULT);
  setpath(L, "cpath", LUA_CPATH, LUA_CPATH_DEFAULT);
  lua_pushliteral(L, LUA_DIRSEP "\n" LUA_PATHSEP "\n" LUA_PATH_MARK "\n" LUA_EXECDIR "\n" LUA_IGMARK);
  fn_01195(L, -2, "config");
  luaL_findtable(L, LUA_REGISTRYINDEX, "_LOADED", 2);
  fn_01195(L, -2, "loaded");
  lua_newtable(L);
  fn_01195(L, -2, "preload");
  lua_pushvalue(L, LUA_GLOBALSINDEX);
  luaL_register(L, NULL, ll_funcs);
  lua_pop(L, 1);
  return 1;
}
