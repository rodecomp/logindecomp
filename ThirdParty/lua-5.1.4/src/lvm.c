#include <stddef.h>
#include <string.h>
#include "lua.h"
#include "lobject.h"
#include "lstate.h"
#include "ltm.h"
#include "lvm.h"

// OFFSET: 0x0043543E
// FUNCTION: fn_01553
const TValue* luaV_tonumber(const TValue* obj, TValue* n) {
  lua_Number num;
  if (ttisnumber(obj)) {
    return obj;
  }
  if (ttisstring(obj) && luaO_str2d(svalue(obj), &num)) {
    setnvalue(n, num);
    return n;
  } else {
    return NULL;
  }
}

// OFFSET: 0x00433E26
// FUNCTION: fn_01544
const TValue* getcompTM(lua_State* L, Table* mt1, Table* mt2, TMS event) {
  const TValue* tm1 = fasttm(L, mt1, event);
  const TValue* tm2;
  if (tm1 == NULL) {
    return NULL;
  }
  if (mt1 == mt2) {
    return tm1;
  }
  tm2 = fasttm(L, mt2, event);
  if (tm2 == NULL) {
    return NULL;
  }
  if (luaO_rawequalObj(tm1, tm2)) {
    return tm1;
  }
  return NULL;
}

// OFFSET: 0x00433EA6
// FUNCTION: fn_01545
int l_strcmp(const TString* ls, const TString* rs) {
  const char* l = getstr(ls);
  size_t ll = ls->tsv.len;
  const char* r = getstr(rs);
  size_t lr = rs->tsv.len;
  for (;;) {
    int temp = strcoll(l, r);
    if (temp != 0) {
      return temp;
    } else {
      size_t len = strlen(l);
      if (len == lr) {
        return (len == ll) ? 0 : 1;
      } else if (len == ll) {
        return -1;
      }
      len++;
      l += len;
      ll -= len;
      r += len;
      lr -= len;
    }
  }
}
