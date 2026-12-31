#include <stddef.h>
#include "lua.h"
#include "lfunc.h"
#include "lobject.h"

// OFFSET: 0x00431B09
// FUNCTION: fn_01473
const char *luaF_getlocalname(const Proto *f, int local_number, int pc) {
  int i;
  for (i = 0; i < f->sizelocvars && f->locvars[i].startpc <= pc; i++) {
    if (pc < f->locvars[i].endpc) {
      local_number--;
      if (local_number == 0)
        return getstr(f->locvars[i].varname);
    }
  }
  return NULL;
}
