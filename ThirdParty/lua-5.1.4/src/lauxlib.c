#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lua.h"
#include "lauxlib.h"

#define lua_pop(L, n) lua_settop(L, -(n) - 1)
#define lua_isnil(L, n) (lua_type(L, (n)) == LUA_TNIL)
#define lua_istable(L, n) (lua_type(L, (n)) == LUA_TTABLE)
#define lua_isnoneornil(L, n) (lua_type(L, (n)) <= 0)
#define lua_pushliteral(L, s) lua_pushlstring(L, s, (sizeof(s) / sizeof(char)) - 1)
#define lua_tostring(L, i) lua_tolstring(L, (i), NULL)
#define luaL_typename(L, i) lua_typename(L, lua_type(L, (i)))
#define luaL_getmetatable(L, n) lua_getfield(L, LUA_REGISTRYINDEX, (n))

#define LIMIT (LUA_MINSTACK/2)
#define bufflen(B) ((B)->p - (B)->buffer)
#define abs_index(L, i) ((i) > 0 || (i) <= LUA_REGISTRYINDEX ? (i) : lua_gettop(L) + (i) + 1)

extern lua_Integer lua_tointeger(lua_State* L, int idx);
extern int lua_getinfo(lua_State* L, const char* what, lua_Debug* ar);

// GLOBAL: gl_00205
static char where_empty_string;

typedef struct LoadF {
  /* 0000 */ int extraline;
  /* 0004 */ FILE* f;
  /* 0008 */ char buff[LUAL_BUFFERSIZE];
} LoadF;

typedef struct LoadS {
  /* 0000 */ const char* s;
  /* 0004 */ size_t size;
} LoadS;

// OFFSET: 0x0042267B
// FUNCTION: fn_01217
const char* getF(lua_State* L, void* ud, size_t* size) {
  LoadF* lf = (LoadF*)ud;
  (void)L;
  if (lf->extraline) {
    lf->extraline = 0;
    *size = 1;
    return "\n";
  }
  if (feof(lf->f)) {
    return NULL;
  }
  *size = fread(lf->buff, 1, sizeof(lf->buff), lf->f);
  return (*size > 0) ? lf->buff : NULL;
}

// OFFSET: 0x004226D3
// FUNCTION: fn_01218
const char* getS(lua_State* L, void* ud, size_t* size) {
  LoadS* ls = (LoadS*)ud;
  (void)L;
  if (ls->size == 0) {
    return NULL;
  }
  *size = ls->size;
  ls->size = 0;
  return ls->s;
}

// OFFSET: 0x004226F1
// FUNCTION: fn_01219
void* l_alloc(void* ud, void* ptr, size_t osize, size_t nsize) {
  (void)ud;
  (void)osize;
  if (nsize == 0) {
    free(ptr);
    return NULL;
  }
  return realloc(ptr, nsize);
}

// OFFSET: 0x00422608
// FUNCTION: fn_01215
int emptybuffer(luaL_Buffer* B) {
  size_t l = bufflen(B);
  if (l == 0) {
    return 0;
  } else {
    lua_pushlstring(B->L, B->buffer, l);
    B->p = B->buffer;
    B->lvl++;
    return 1;
  }
}

// OFFSET: 0x004225A5
// FUNCTION: fn_01214
void adjuststack(luaL_Buffer* B) {
  if (B->lvl > 1) {
    lua_State* L = B->L;
    int toget = 1;
    size_t toplen = lua_objlen(L, -1);
    do {
      size_t l = lua_objlen(L, -(toget + 1));
      if (B->lvl - toget + 1 >= LIMIT || toplen > l) {
        toplen += l;
        toget++;
      } else {
        break;
      }
    } while (toget < B->lvl);
    lua_concat(L, toget);
    B->lvl = B->lvl - toget + 1;
  }
}

// OFFSET: 0x00422715
// FUNCTION: fn_01220
LUALIB_API void luaL_addlstring(luaL_Buffer* B, const char* s, size_t l) {
  while (l--) {
    ((void)((B->p < (B->buffer + LUAL_BUFFERSIZE)) || luaL_prepbuffer(B)),
     (*B->p++ = *s++));
  }
}

// OFFSET: 0x00422756
// FUNCTION: fn_01221
LUALIB_API void luaL_addstring(luaL_Buffer* B, const char* s) {
  luaL_addlstring(B, s, strlen(s));
}

// OFFSET: 0x00422772
// FUNCTION: fn_01222
LUALIB_API void luaL_addvalue(luaL_Buffer* B) {
  size_t vl;
  lua_State* L = B->L;
  const char* s = lua_tolstring(L, -1, &vl);
  if (vl <= (size_t)((B->buffer + LUAL_BUFFERSIZE) - B->p)) {
    memcpy(B->p, s, vl);
    B->p += vl;
    lua_settop(L, -2);
  } else {
    if (emptybuffer(B)) {
      lua_insert(L, -2);
    }
    B->lvl++;
    adjuststack(B);
  }
}

// OFFSET: 0x004227DB
// FUNCTION: fn_01223
LUALIB_API int luaL_argerror(lua_State* L, int narg, const char* extramsg) {
  lua_Debug ar;
  if (!lua_getstack(L, 0, &ar)) {
    return luaL_error(L, "bad argument #%d (%s)", narg, extramsg);
  }
  lua_getinfo(L, "n", &ar);
  if (strcmp(ar.namewhat, "method") == 0) {
    narg--;
    if (narg == 0) {
      return luaL_error(L, "calling '%s' on bad self (%s)", ar.name, extramsg);
    }
  }
  if (ar.name == NULL) {
    ar.name = "?";
  }
  return luaL_error(L, "bad argument #%d to '%s' (%s)", narg, ar.name, extramsg);
}

// OFFSET: 0x0042287F
// FUNCTION: fn_01224
LUALIB_API void luaL_buffinit(lua_State* L, luaL_Buffer* B) {
  B->L = L;
  B->p = B->buffer;
  B->lvl = 0;
}

// OFFSET: 0x004231E8
// FUNCTION: fn_01250
LUALIB_API void luaL_where(lua_State* L, int level) {
  lua_Debug ar;
  if (lua_getstack(L, level, &ar)) {
    lua_getinfo(L, "Sl", &ar);
    if (ar.currentline > 0) {
      lua_pushfstring(L, "%s:%d: ", ar.short_src, ar.currentline);
      return;
    }
  }
  lua_pushlstring(L, &where_empty_string, 0);
}

// OFFSET: 0x00422AFE
// FUNCTION: fn_01234
LUALIB_API int luaL_error(lua_State* L, const char* fmt, ...) {
  va_list argp;
  va_start(argp, fmt);
  luaL_where(L, 1);
  lua_pushvfstring(L, fmt, argp);
  va_end(argp);
  lua_concat(L, 2);
  return lua_error(L);
}

// OFFSET: 0x004231AF
// FUNCTION: fn_01249
LUALIB_API int luaL_typerror(lua_State* L, int narg, const char* tname) {
  const char* msg = lua_pushfstring(L, "%s expected, got %s", tname, luaL_typename(L, narg));
  return luaL_argerror(L, narg, msg);
}

// OFFSET: 0x00423289
// FUNCTION: fn_01252
static void tag_error(lua_State* L, int narg, int tag) {
  luaL_typerror(L, narg, lua_typename(L, tag));
}

// OFFSET: 0x004228E7
// FUNCTION: fn_01226
void luaL_checkany(lua_State* L, int narg) {
  if (lua_type(L, narg) == LUA_TNONE) {
    luaL_argerror(L, narg, "value expected");
  }
}

// OFFSET: 0x0042294E
// FUNCTION: fn_01228
const char* luaL_checklstring(lua_State* L, int narg, size_t* len) {
  const char* s = lua_tolstring(L, narg, len);
  if (!s) {
    tag_error(L, narg, LUA_TSTRING);
  }
  return s;
}

// OFFSET: 0x0042297E
// FUNCTION: fn_01229
lua_Number luaL_checknumber(lua_State* L, int narg) {
  lua_Number d = lua_tonumber(L, narg);
  if (d == 0 && !lua_isnumber(L, narg)) {
    tag_error(L, narg, LUA_TNUMBER);
  }
  return d;
}

// OFFSET: 0x00422911
// FUNCTION: fn_01227
lua_Integer luaL_checkinteger(lua_State* L, int narg) {
  lua_Integer d = lua_tointeger(L, narg);
  if (d == 0 && !lua_isnumber(L, narg)) {
    tag_error(L, narg, LUA_TNUMBER);
  }
  return d;
}

// OFFSET: 0x004230D5
// FUNCTION: fn_01244
LUALIB_API const char* luaL_optlstring(lua_State* L, int narg, const char* def, size_t* len) {
  if (lua_isnoneornil(L, narg)) {
    if (len) {
      *len = (def ? strlen(def) : 0);
    }
    return def;
  } else {
    return luaL_checklstring(L, narg, len);
  }
}

// OFFSET: 0x004229D3
// FUNCTION: fn_01230
LUALIB_API int luaL_checkoption(lua_State* L, int narg, const char* def, const char* const lst[]) {
  const char* name = def ? luaL_optlstring(L, narg, def, NULL) : luaL_checklstring(L, narg, NULL);
  int i;
  for (i = 0; lst[i]; i++) {
    if (strcmp(lst[i], name) == 0) {
      return i;
    }
  }
  return luaL_argerror(L, narg, lua_pushfstring(L, "invalid option '%s'", name));
}

// OFFSET: 0x00422F0E
// FUNCTION: fn_01240
LUALIB_API int luaL_newmetatable(lua_State* L, const char* tname) {
  luaL_getmetatable(L, tname);
  if (!lua_isnil(L, -1)) {
    return 0;
  }
  lua_pop(L, 1);
  lua_createtable(L, 0, 0);
  lua_pushvalue(L, -1);
  lua_setfield(L, LUA_REGISTRYINDEX, tname);
  return 1;
}

// OFFSET: 0x00422A94
// FUNCTION: fn_01233
LUALIB_API void* luaL_checkudata(lua_State* L, int ud, const char* tname) {
  void* p = lua_touserdata(L, ud);
  if (p != NULL) {
    if (lua_getmetatable(L, ud)) {
      luaL_getmetatable(L, tname);
      if (lua_rawequal(L, -1, -2)) {
        lua_pop(L, 2);
        return p;
      }
    }
  }
  luaL_typerror(L, ud, tname);
  return NULL;
}

// OFFSET: 0x00422A4E
// FUNCTION: fn_01231
LUALIB_API void luaL_checkstack(lua_State* L, int space, const char* mes) {
  if (!lua_checkstack(L, space)) {
    luaL_error(L, "stack overflow (%s)", mes);
  }
}

// OFFSET: 0x00422A77
// FUNCTION: fn_01232
LUALIB_API void luaL_checktype(lua_State* L, int narg, int t) {
  if (lua_type(L, narg) != t) {
    tag_error(L, narg, t);
  }
}

// OFFSET: 0x0042311F
// FUNCTION: fn_01245
LUALIB_API lua_Number luaL_optnumber(lua_State* L, int narg, lua_Number def) {
  return lua_isnoneornil(L, narg) ? def : luaL_checknumber(L, narg);
}

// OFFSET: 0x004230AD
// FUNCTION: fn_01243
LUALIB_API lua_Integer luaL_optinteger(lua_State* L, int narg, lua_Integer def) {
  return lua_isnoneornil(L, narg) ? def : luaL_checkinteger(L, narg);
}

// OFFSET: 0x00422BFE
// FUNCTION: fn_01236
LUALIB_API int luaL_getmetafield(lua_State* L, int obj, const char* event) {
  if (!lua_getmetatable(L, obj)) {
    return 0;
  }
  lua_pushstring(L, event);
  lua_rawget(L, -2);
  if (lua_isnil(L, -1)) {
    lua_pop(L, 2);
    return 0;
  } else {
    lua_remove(L, -2);
    return 1;
  }
}

// OFFSET: 0x00422896
// FUNCTION: fn_01225
int luaL_callmeta(lua_State* L, int obj, const char* e) {
  obj = abs_index(L, obj);
  if (!luaL_getmetafield(L, obj, e)) {
    return 0;
  }
  lua_pushvalue(L, obj);
  lua_call(L, 1, 1);
  return 1;
}

// OFFSET: 0x00422B31
// FUNCTION: fn_01235
LUALIB_API const char* luaL_findtable(lua_State* L, int idx, const char* fname, int szhint) {
  const char* e;
  lua_pushvalue(L, idx);
  do {
    e = strchr(fname, '.');
    if (e == NULL) {
      e = fname + strlen(fname);
    }
    lua_pushlstring(L, fname, e - fname);
    lua_rawget(L, -2);
    if (lua_isnil(L, -1)) {
      lua_pop(L, 1);
      lua_createtable(L, 0, (*e == '.' ? 1 : szhint));
      lua_pushlstring(L, fname, e - fname);
      lua_pushvalue(L, -2);
      lua_settable(L, -4);
    } else if (!lua_istable(L, -1)) {
      lua_pop(L, 2);
      return fname;
    }
    lua_remove(L, -2);
    fname = e + 1;
  } while (*e == '.');
  return NULL;
}

// INLINED
static __forceinline int libsize(const luaL_Reg* l) {
  int size = 0;
  for (; l->name; l++) {
    size++;
  }
  return size;
}

// OFFSET: 0x00422F8C
// FUNCTION: fn_01242
LUALIB_API void luaI_openlib(lua_State* L, const char* libname, const luaL_Reg* l, int nup) {
  if (libname) {
    int size = libsize(l);
    luaL_findtable(L, LUA_REGISTRYINDEX, "_LOADED", 1);
    lua_getfield(L, -1, libname);
    if (!lua_istable(L, -1)) {
      lua_pop(L, 1);
      if (luaL_findtable(L, LUA_GLOBALSINDEX, libname, size) != NULL) {
        luaL_error(L, "name conflict for module '%s'", libname);
      }
      lua_pushvalue(L, -1);
      lua_setfield(L, -3, libname);
    }
    lua_remove(L, -2);
    lua_insert(L, -(nup + 1));
  }
  for (; l->name; l++) {
    int i;
    for (i = 0; i < nup; i++) {
      lua_pushvalue(L, -nup);
    }
    lua_pushcclosure(L, l->func, nup);
    lua_setfield(L, -(nup + 2), l->name);
  }
  lua_pop(L, nup);
}

// OFFSET: 0x00423197
// FUNCTION: fn_01248
LUALIB_API void luaL_register(lua_State* L, const char* libname, const luaL_Reg* l) {
  luaI_openlib(L, libname, l, 0);
}

// OFFSET: 0x00423153
// FUNCTION: fn_01246
LUALIB_API char* luaL_prepbuffer(luaL_Buffer* B) {
  if (emptybuffer(B)) {
    adjuststack(B);
  }
  return B->buffer;
}

// OFFSET: 0x00423172
// FUNCTION: fn_01247
LUALIB_API void luaL_pushresult(luaL_Buffer* B) {
  emptybuffer(B);
  lua_concat(B->L, B->lvl);
  B->lvl = 1;
}

// OFFSET: 0x00422C50
// FUNCTION: fn_01237
LUALIB_API const char* luaL_gsub(lua_State* L, const char* s, const char* p, const char* r) {
  const char* wild;
  size_t l = strlen(p);
  luaL_Buffer b;
  b.lvl = 0;
  b.L = L;
  b.p = b.buffer;
  while ((wild = strstr(s, p)) != NULL) {
    luaL_addlstring(&b, s, wild - s);
    luaL_addstring(&b, r);
    s = wild + l;
  }
  luaL_addstring(&b, s);
  luaL_pushresult(&b);
  return lua_tostring(L, -1);
}

// OFFSET: 0x00422635
// FUNCTION: fn_01216
int errfile(lua_State* L, const char* what, int fnameindex) {
  const char* serr = strerror(errno);
  const char* filename = lua_tolstring(L, fnameindex, NULL) + 1;
  lua_pushfstring(L, "cannot %s %s: %s", what, filename, serr);
  lua_remove(L, fnameindex);
  return 6;
}

// OFFSET: 0x00422D48
// FUNCTION: fn_01239
LUALIB_API int luaL_loadfile(lua_State* L, const char* filename) {
  LoadF lf;
  int status, readstatus;
  int c;
  int fnameindex = lua_gettop(L) + 1;
  lf.extraline = 0;
  if (filename == NULL) {
    lua_pushliteral(L, "=stdin");
    lf.f = stdin;
  } else {
    lua_pushfstring(L, "@%s", filename);
    lf.f = fopen(filename, "r");
    if (lf.f == NULL) {
      return errfile(L, "open", fnameindex);
    }
  }
  c = getc(lf.f);
  if (c == '#') {
    lf.extraline = 1;
    while ((c = getc(lf.f)) != EOF && c != '\n') {
    }
    if (c == '\n') {
      c = getc(lf.f);
    }
  }
  // GLOBAL: gl_00235
  static char fileSignature[] = LUA_SIGNATURE;
  if (c == fileSignature[0] && filename) {
    lf.f = freopen(filename, "rb", lf.f);
    if (lf.f == NULL) {
      return errfile(L, "reopen", fnameindex);
    }
    // GLOBAL: gl_00236
    static char reopenSignature[] = LUA_SIGNATURE;
    while ((c = getc(lf.f)) != EOF && c != reopenSignature[0]) {
    }
    lf.extraline = 0;
  }
  ungetc(c, lf.f);
  status = lua_load(L, getF, &lf, lua_tostring(L, -1));
  readstatus = ferror(lf.f);
  if (filename) {
    fclose(lf.f);
  }
  if (readstatus) {
    lua_settop(L, fnameindex);
    return errfile(L, "read", fnameindex);
  }
  lua_remove(L, fnameindex);
  return status;
}

// OFFSET: 0x00422D1E
// FUNCTION: fn_01238
LUALIB_API int luaL_loadbuffer(lua_State* L, const char* buff, size_t size, const char* name) {
  LoadS ls;
  ls.s = buff;
  ls.size = size;
  return lua_load(L, getS, &ls, name);
}

// OFFSET: 0x0042325C
// FUNCTION: fn_01251
static int panic(lua_State* L) {
  (void)L;
  fprintf(stderr, "PANIC: unprotected error in call to Lua API (%s)\n", lua_tostring(L, -1));
  return 0;
}

// OFFSET: 0x00422F66
// FUNCTION: fn_01241
LUALIB_API lua_State* luaL_newstate(void) {
  lua_State* L = lua_newstate(l_alloc, NULL);
  if (L) {
    lua_atpanic(L, &panic);
  }
  return L;
}
