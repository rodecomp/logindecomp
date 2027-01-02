#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "lua.h"
#include "lauxlib.h"

#define LUA_FILEHANDLE "FILE*"
#define IO_INPUT 1
#define IO_OUTPUT 2
#define tofilep(L) ((FILE**)luaL_checkudata(L, 1, LUA_FILEHANDLE))
#define pushliteral(L, s) lua_pushlstring(L, s, sizeof(s) - 1)

extern void lua_replace(lua_State* L, int idx);
extern lua_Integer lua_tointeger(lua_State* L, int idx);
extern void luaL_checkany(lua_State* L, int narg);
extern const char* luaL_checklstring(lua_State* L, int narg, size_t* len);

// GLOBAL: gl_00188
static const char* const fnames[] = {"input", "output"};

// GLOBAL: gl_00144
static const int seek_mode[] = {SEEK_SET, SEEK_CUR, SEEK_END};

// GLOBAL: gl_00145
static const char* const seek_modenames[] = {"set", "cur", "end", NULL};

// GLOBAL: gl_00146
static const int setvbuf_mode[] = {_IONBF, _IOFBF, _IOLBF};

// GLOBAL: gl_00147
static const char* const setvbuf_modenames[] = {"no", "full", "line", NULL};

// OFFSET: 0x004378DF
// FUNCTION: fn_01652
int pushresult(lua_State* L, int ok, const char* filename) {
  int err = errno;
  if (ok) {
    lua_pushboolean(L, 1);
    return 1;
  }
  lua_pushnil(L);
  if (filename)
    lua_pushfstring(L, "%s: %s", filename, strerror(err));
  else
    lua_pushfstring(L, "%s", strerror(err));
  lua_pushinteger(L, err);
  return 3;
}

// OFFSET: 0x004372FE
// FUNCTION: fn_01639
void fileerror(lua_State* L, int arg, const char* filename) {
  lua_pushfstring(L, "%s: %s", filename, strerror(errno));
  luaL_argerror(L, arg, lua_tolstring(L, -1, NULL));
}

// OFFSET: 0x00436DC4
// FUNCTION: fn_01616
int io_type(lua_State* L) {
  FILE** p;
  luaL_checkany(L, 1);
  p = (FILE**)lua_touserdata(L, 1);
  lua_getfield(L, LUA_REGISTRYINDEX, LUA_FILEHANDLE);
  if (!p || !lua_getmetatable(L, 1) || !lua_rawequal(L, -2, -1))
    lua_pushnil(L);
  else if (!*p)
    pushliteral(L, "closed file");
  else
    pushliteral(L, "file");
  return 1;
}

// OFFSET: 0x00437ACD
// FUNCTION: fn_01655
FILE* tofile(lua_State* L) {
  FILE** p = tofilep(L);
  if (!*p)
    luaL_error(L, "attempt to use a closed file");
  return *p;
}

// OFFSET: 0x004378A8
// FUNCTION: fn_01651
FILE** newfile(lua_State* L) {
  FILE** p = (FILE**)lua_newuserdata(L, sizeof(FILE*));
  *p = NULL;
  lua_getfield(L, LUA_REGISTRYINDEX, LUA_FILEHANDLE);
  lua_setmetatable(L, -2);
  return p;
}

// OFFSET: 0x0043769A
// FUNCTION: fn_01646
int io_noclose(lua_State* L) {
  lua_pushnil(L);
  pushliteral(L, "cannot close standard file");
  return 2;
}

// OFFSET: 0x004376BC
// FUNCTION: fn_01647
int io_pclose(lua_State* L) {
  FILE** p = tofilep(L);
  int ok = _pclose(*p) != -1;
  *p = NULL;
  return pushresult(L, ok, NULL);
}

// OFFSET: 0x00437665
// FUNCTION: fn_01645
int io_fclose(lua_State* L) {
  FILE** p = tofilep(L);
  int ok = fclose(*p) == 0;
  *p = NULL;
  return pushresult(L, ok, NULL);
}

// OFFSET: 0x0043724B
// FUNCTION: fn_01636
int aux_close(lua_State* L) {
  lua_getfenv(L, 1);
  lua_getfield(L, -1, "__close");
  return lua_tocfunction(L, -1)(L);
}

// OFFSET: 0x00436E42
// FUNCTION: fn_01617
int io_close(lua_State* L) {
  if (lua_type(L, 1) == LUA_TNONE)
    lua_rawgeti(L, LUA_ENVIRONINDEX, IO_OUTPUT);
  tofile(L);
  return aux_close(L);
}

// OFFSET: 0x00436E77
// FUNCTION: fn_01618
int f_gc(lua_State* L) {
  if (*tofilep(L))
    aux_close(L);
  return 0;
}

// OFFSET: 0x00436E9E
// FUNCTION: fn_01619
int f_tostring(lua_State* L) {
  FILE* f = *tofilep(L);
  if (!f)
    pushliteral(L, "file (closed)");
  else
    lua_pushfstring(L, "file (%p)", f);
  return 1;
}

// OFFSET: 0x00436EE0
// FUNCTION: fn_01620
int io_open(lua_State* L) {
  const char* filename = luaL_checklstring(L, 1, NULL);
  const char* mode = luaL_optlstring(L, 2, "r", NULL);
  FILE** p = newfile(L);
  *p = fopen(filename, mode);
  return *p ? 1 : pushresult(L, 0, filename);
}

// OFFSET: 0x00436F3E
// FUNCTION: fn_01621
int io_popen(lua_State* L) {
  const char* command = luaL_checklstring(L, 1, NULL);
  const char* mode = luaL_optlstring(L, 2, "r", NULL);
  FILE** p = newfile(L);
  *p = _popen(command, mode);
  return *p ? 1 : pushresult(L, 0, command);
}

// OFFSET: 0x00436F9C
// FUNCTION: fn_01622
int io_tmpfile(lua_State* L) {
  FILE** p = newfile(L);
  *p = tmpfile();
  if (!*p)
    return pushresult(L, 0, NULL);
  return 1;
}

// OFFSET: 0x0043761F
// FUNCTION: fn_01644
FILE* getiofile(lua_State* L, int findex) {
  FILE* f;
  lua_rawgeti(L, LUA_ENVIRONINDEX, findex);
  f = *(FILE**)lua_touserdata(L, -1);
  if (!f)
    luaL_error(L, "standard %s file is closed", fnames[findex - 1]);
  return f;
}

// OFFSET: 0x00437354
// FUNCTION: fn_01641
int g_iofile(lua_State* L, int findex, const char* mode) {
  if (lua_type(L, 1) > LUA_TNIL) {
    const char* filename = lua_tolstring(L, 1, NULL);
    if (filename) {
      FILE** p = newfile(L);
      *p = fopen(filename, mode);
      if (!*p)
        fileerror(L, 1, filename);
    } else {
      tofile(L);
      lua_pushvalue(L, 1);
    }
    lua_rawseti(L, LUA_ENVIRONINDEX, findex);
  }
  lua_rawgeti(L, LUA_ENVIRONINDEX, findex);
  return 1;
}

// OFFSET: 0x00436FCB
// FUNCTION: fn_01623
int io_input(lua_State* L) {
  return g_iofile(L, IO_INPUT, "r");
}

// OFFSET: 0x00436FE2
// FUNCTION: fn_01624
int io_output(lua_State* L) {
  return g_iofile(L, IO_OUTPUT, "w");
}

int io_readline(lua_State* L);

// OFFSET: 0x0043727E
// FUNCTION: fn_01637
void aux_lines(lua_State* L, int idx, int toclose) {
  lua_pushvalue(L, idx);
  lua_pushboolean(L, toclose);
  lua_pushcclosure(L, io_readline, 2);
}

// OFFSET: 0x00436FF9
// FUNCTION: fn_01625
int f_lines(lua_State* L) {
  tofile(L);
  aux_lines(L, 1, 0);
  return 1;
}

// OFFSET: 0x00437018
// FUNCTION: fn_01626
int io_lines(lua_State* L) {
  if (lua_type(L, 1) <= LUA_TNIL) {
    lua_rawgeti(L, LUA_ENVIRONINDEX, IO_INPUT);
    return f_lines(L);
  } else {
    const char* filename = luaL_checklstring(L, 1, NULL);
    FILE** p = newfile(L);
    *p = fopen(filename, "r");
    if (!*p)
      fileerror(L, 1, filename);
    aux_lines(L, lua_gettop(L), 1);
    return 1;
  }
}

// OFFSET: 0x004379FB
// FUNCTION: fn_01654
int read_line(lua_State* L, FILE* f) {
  luaL_Buffer b;
  luaL_buffinit(L, &b);
  for (;;) {
    char* p = luaL_prepbuffer(&b);
    size_t len;
    if (fgets(p, LUAL_BUFFERSIZE, f) == NULL) {
      luaL_pushresult(&b);
      return lua_objlen(L, -1) > 0;
    }
    len = strlen(p);
    if (len && p[len - 1] == '\n') {
      b.p += len - 1;
      luaL_pushresult(&b);
      return 1;
    }
    b.p += len;
  }
}

// OFFSET: 0x0043794E
// FUNCTION: fn_01653
int read_chars(lua_State* L, FILE* f, size_t count) {
  size_t chunk;
  size_t n;
  luaL_Buffer b;
  luaL_buffinit(L, &b);
  chunk = LUAL_BUFFERSIZE;
  do {
    char* p = luaL_prepbuffer(&b);
    if (chunk > count)
      chunk = count;
    n = fread(p, 1, chunk, f);
    b.p += n;
    count -= n;
  } while (count && n == chunk);
  luaL_pushresult(&b);
  return count == 0 || lua_objlen(L, -1) > 0;
}

// OFFSET: 0x004373DE
// FUNCTION: fn_01642
int g_read(lua_State* L, FILE* f, int first) {
  int nargs = lua_gettop(L) - 1;
  int i, success;
  clearerr(f);
  if (nargs == 0) {
    success = read_line(L, f);
    i = first + 1;
  } else {
    luaL_checkstack(L, nargs + LUA_MINSTACK, "too many arguments");
    success = 1;
    for (i = first; nargs-- && success; i++) {
      if (lua_type(L, i) == LUA_TNUMBER) {
        size_t count = (size_t)lua_tointeger(L, i);
        if (!count) {
          int c = getc(f);
          ungetc(c, f);
          lua_pushlstring(L, NULL, 0);
          success = c != EOF;
        } else {
          success = read_chars(L, f, count);
        }
      } else {
        const char* format = lua_tolstring(L, i, NULL);
        if (!format || *format != '*')
          luaL_argerror(L, i, "invalid option");
        switch (format[1]) {
          case 'n': {
            lua_Number value;
            if (fscanf(f, "%lf", &value) == 1) {
              lua_pushnumber(L, value);
              success = 1;
            } else {
              lua_pushnil(L);
              success = 0;
            }
            break;
          }
          case 'l':
            success = read_line(L, f);
            break;
          case 'a':
            read_chars(L, f, (size_t)-1);
            success = 1;
            break;
          default:
            return luaL_argerror(L, i, "invalid format");
        }
      }
    }
  }
  if (ferror(f))
    return pushresult(L, 0, NULL);
  if (!success) {
    lua_settop(L, -2);
    lua_pushnil(L);
  }
  return i - first;
}

// OFFSET: 0x00437096
// FUNCTION: fn_01627
int io_read(lua_State* L) {
  return g_read(L, getiofile(L, IO_INPUT), 1);
}

// OFFSET: 0x004370B5
// FUNCTION: fn_01628
int f_read(lua_State* L) {
  return g_read(L, tofile(L), 2);
}

// OFFSET: 0x004376F4
// FUNCTION: fn_01648
int io_readline(lua_State* L) {
  FILE* f = *(FILE**)lua_touserdata(L, lua_upvalueindex(1));
  int success;
  if (!f)
    luaL_error(L, "file is already closed");
  success = read_line(L, f);
  if (ferror(f))
    return luaL_error(L, "%s", strerror(errno));
  if (success)
    return 1;
  if (lua_toboolean(L, lua_upvalueindex(2))) {
    lua_settop(L, 0);
    lua_pushvalue(L, lua_upvalueindex(1));
    aux_close(L);
  }
  return 0;
}

// OFFSET: 0x00437585
// FUNCTION: fn_01643
int g_write(lua_State* L, FILE* f, int arg) {
  int nargs = lua_gettop(L) - 1;
  int ok = 1;
  for (; nargs--; arg++) {
    if (lua_type(L, arg) == LUA_TNUMBER) {
      ok = ok && fprintf(f, "%.14g", lua_tonumber(L, arg)) > 0;
    } else {
      size_t len;
      const char* s = luaL_checklstring(L, arg, &len);
      ok = ok && fwrite(s, 1, len, f) == len;
    }
  }
  return pushresult(L, ok, NULL);
}

// OFFSET: 0x004370D1
// FUNCTION: fn_01629
int io_write(lua_State* L) {
  return g_write(L, getiofile(L, IO_OUTPUT), 1);
}

// OFFSET: 0x004370F0
// FUNCTION: fn_01630
int f_write(lua_State* L) {
  return g_write(L, tofile(L), 2);
}

// OFFSET: 0x0043710C
// FUNCTION: fn_01631
int f_seek(lua_State* L) {
  FILE* f = tofile(L);
  int op = luaL_checkoption(L, 2, "cur", seek_modenames);
  long offset = luaL_optinteger(L, 3, 0);
  if (fseek(f, offset, seek_mode[op]))
    return pushresult(L, 0, NULL);
  lua_pushinteger(L, ftell(f));
  return 1;
}

// OFFSET: 0x00437179
// FUNCTION: fn_01632
int f_setvbuf(lua_State* L) {
  FILE* f = tofile(L);
  int op = luaL_checkoption(L, 2, NULL, setvbuf_modenames);
  size_t size = (size_t)luaL_optinteger(L, 3, LUAL_BUFFERSIZE);
  int result = setvbuf(f, NULL, setvbuf_mode[op], size);
  return pushresult(L, result == 0, NULL);
}

// OFFSET: 0x004371D5
// FUNCTION: fn_01633
int io_flush(lua_State* L) {
  return pushresult(L, fflush(getiofile(L, IO_OUTPUT)) == 0, NULL);
}

// OFFSET: 0x00437200
// FUNCTION: fn_01634
int f_flush(lua_State* L) {
  return pushresult(L, fflush(tofile(L)) == 0, NULL);
}

// GLOBAL: gl_00189
static const luaL_Reg iolib[] = {
  {"close", io_close},
  {"flush", io_flush},
  {"input", io_input},
  {"lines", io_lines},
  {"open", io_open},
  {"output", io_output},
  {"popen", io_popen},
  {"read", io_read},
  {"tmpfile", io_tmpfile},
  {"type", io_type},
  {"write", io_write},
  {NULL, NULL}
};

// GLOBAL: gl_00190
static const luaL_Reg flib[] = {
  {"close", io_close},
  {"flush", f_flush},
  {"lines", f_lines},
  {"read", f_read},
  {"seek", f_seek},
  {"setvbuf", f_setvbuf},
  {"write", f_write},
  {"__gc", f_gc},
  {"__tostring", f_tostring},
  {NULL, NULL}
};

// OFFSET: 0x004372AB
// FUNCTION: fn_01638
void createstdfile(lua_State* L, FILE* f, int k, const char* name) {
  *newfile(L) = f;
  if (k > 0) {
    lua_pushvalue(L, -1);
    lua_rawseti(L, LUA_ENVIRONINDEX, k);
  }
  lua_pushvalue(L, -2);
  lua_setfenv(L, -2);
  lua_setfield(L, -3, name);
}

// OFFSET: 0x00437878
// FUNCTION: fn_01650
void newfenv(lua_State* L, lua_CFunction closefn) {
  lua_createtable(L, 0, 1);
  lua_pushcclosure(L, closefn, 0);
  lua_setfield(L, -2, "__close");
}

// OFFSET: 0x0043778D
// FUNCTION: fn_01649
int luaopen_io(lua_State* L) {
  luaL_newmetatable(L, LUA_FILEHANDLE);
  lua_pushvalue(L, -1);
  lua_setfield(L, -2, "__index");
  luaL_register(L, NULL, flib);
  newfenv(L, io_fclose);
  lua_replace(L, LUA_ENVIRONINDEX);
  luaL_register(L, "io", iolib);
  newfenv(L, io_noclose);
  createstdfile(L, stdin, IO_INPUT, "stdin");
  createstdfile(L, stdout, IO_OUTPUT, "stdout");
  createstdfile(L, stderr, 0, "stderr");
  lua_settop(L, -2);
  lua_getfield(L, -1, "popen");
  newfenv(L, io_pclose);
  lua_setfenv(L, -2);
  lua_settop(L, -2);
  return 1;
}
