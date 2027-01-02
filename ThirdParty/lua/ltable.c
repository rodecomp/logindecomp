#include <math.h>
#include <string.h>
#include "lua.h"
#include "lgc.h"
#include "lobject.h"
#include "lstate.h"
#include "ltable.h"


#define luaM_reallocv(L, b, on, n, e) \
  ((cast(size_t, (n)+1) <= MAX_SIZET/(e)) ? \
    luaM_realloc_(L, (b), (on)*(e), (n)*(e)) : \
    luaM_toobig(L))
#define luaM_reallocvector(L, v, oldn, n, t) \
  ((v)=cast(t *, luaM_reallocv(L, v, oldn, n, sizeof(t))))
#define luaM_newvector(L, n, t) cast(t *, luaM_reallocv(L, NULL, 0, n, sizeof(t)))
#define luaM_new(L, t) cast(t *, luaM_realloc_(L, NULL, 0, sizeof(t)))
#define luaM_freemem(L, b, s) luaM_realloc_(L, (b), (s), 0)
#define luaM_free(L, b) luaM_freemem(L, b, sizeof(*(b)))
#define luaM_freearray(L, b, n, t) luaM_freemem(L, b, (n) * sizeof(t))

LUAI_FUNC void *luaM_realloc_(lua_State *L, void *block, size_t osize, size_t nsize);
LUAI_FUNC void *luaM_toobig(lua_State *L);
LUAI_FUNC void luaG_runerror(lua_State *L, const char *fmt, ...);
LUAI_FUNC const TValue *luaH_get(Table *t, const TValue *key);
LUAI_FUNC void rehash(lua_State *L, Table *t, const TValue *ek);
LUAI_FUNC void resize(lua_State *L, Table *t, int nasize, int nhsize);
static void setarrayvector(lua_State *L, Table *t, int size);
static void setnodevector(lua_State *L, Table *t, int size);
TValue *newkey(lua_State *L, Table *t, const TValue *key);
LUAI_FUNC TValue *luaH_set(lua_State *L, Table *t, const TValue *key);
LUAI_FUNC TValue *luaH_setnum(lua_State *L, Table *t, int key);

#define setnvalue(obj,x) \
  { \
    TValue *i_o = (obj); \
    i_o->value.n = (x); \
    i_o->tt = LUA_TNUMBER; \
  }
#define setobj2s setobj
#define setobj2t setobj

#define MAXBITS 26
#define MAXASIZE (1 << MAXBITS)

#define hashpow2(t, n) (gnode(t, lmod((n), sizenode(t))))

#define hashstr(t, str) hashpow2(t, (str)->tsv.hash)
#define hashboolean(t, p) hashpow2(t, p)

#define hashmod(t, n) (gnode(t, ((n) % ((sizenode(t) - 1) | 1))))

#define hashpointer(t, p) hashmod(t, IntPoint(p))

#define numints cast_int(sizeof(lua_Number) / sizeof(int))

#define dummynode (&dummynode_)

// GLOBAL: gl_00126
static const Node dummynode_ = {
  {{NULL}, LUA_TNIL},
  {{{NULL}, LUA_TNIL, NULL}}
};

// OFFSET: 0x00432DA5
// FUNCTION: fn_01511
static Node *hashnum(const Table *t, lua_Number n) {
  unsigned int a[numints];
  int i;
  if (luai_numeq(n, 0))
    return gnode(t, 0);
  memcpy(a, &n, sizeof(a));
  for (i = 1; i < numints; i++)
    a[0] += a[i];
  return hashmod(t, a[0]);
}

// OFFSET: 0x00433209
// FUNCTION: fn_01523
static Node *mainposition(const Table *t, const TValue *key) {
  switch (ttype(key)) {
    case LUA_TNUMBER:
      return hashnum(t, nvalue(key));
    case LUA_TSTRING:
      return hashstr(t, rawtsvalue(key));
    case LUA_TBOOLEAN:
      return hashboolean(t, bvalue(key));
    case LUA_TLIGHTUSERDATA:
      return hashpointer(t, pvalue(key));
    default:
      return hashpointer(t, gcvalue(key));
  }
}

// OFFSET: 0x00433361
// FUNCTION: fn_01525
static int numusearray(const Table *t, int *nums) {
  int lg;
  int ttlg;
  int ause = 0;
  int i = 1;
  for (lg = 0, ttlg = 1; lg <= MAXBITS; lg++, ttlg *= 2) {
    int lc = 0;
    int lim = ttlg;
    if (lim > t->sizearray) {
      lim = t->sizearray;
      if (i > lim)
        break;
    }
    for (; i <= lim; i++) {
      if (!ttisnil(&t->array[i - 1]))
        lc++;
    }
    nums[lg] += lc;
    ause += lc;
  }
  return ause;
}

// OFFSET: 0x00432CB4
// FUNCTION: fn_01508
static int arrayindex(const TValue *key) {
  if (ttisnumber(key)) {
    lua_Number n = nvalue(key);
    int k;
    lua_number2int(k, n);
    if (luai_numeq(cast_num(k), n))
      return k;
  }
  return -1;
}

// OFFSET: 0x00432CEE
// FUNCTION: fn_01509
static int countint(const TValue *key, int *nums) {
  int k = arrayindex(key);
  if (0 < k && k <= MAXASIZE) {
    nums[ceillog2(k)]++;
    return 1;
  } else
    return 0;
}

// OFFSET: 0x00432E4E
// FUNCTION: fn_01513
const TValue *luaH_get(Table *t, const TValue *key) {
  switch (ttype(key)) {
    case LUA_TNIL:
      return luaO_nilobject;
    case LUA_TSTRING:
      return luaH_getstr(t, rawtsvalue(key));
    case LUA_TNUMBER: {
      int k;
      lua_Number n = nvalue(key);
      lua_number2int(k, n);
      if (luai_numeq(cast_num(k), nvalue(key)))
        return luaH_getnum(t, k);
    }
    default: {
      Node *n = mainposition(t, key);
      do {
        if (luaO_rawequalObj(key2tval(n), key))
          return gval(n);
        else
          n = gnext(n);
      } while (n);
      return luaO_nilobject;
    }
  }
}

// OFFSET: 0x00432F39
// FUNCTION: fn_01515
const TValue *luaH_getnum(Table *t, int key) {
  if (cast(unsigned int, key - 1) < cast(unsigned int, t->sizearray))
    return &t->array[key - 1];
  else {
    lua_Number nk = cast_num(key);
    Node *n = hashnum(t, nk);
    do {
      if (ttisnumber(gkey(n)) && luai_numeq(nvalue(gkey(n)), nk))
        return gval(n);
      else
        n = gnext(n);
    } while (n);
    return luaO_nilobject;
  }
}

// OFFSET: 0x00432FA4
// FUNCTION: fn_01516
const TValue *luaH_getstr(Table *t, TString *key) {
  Node *n = hashstr(t, key);
  do {
    if (ttisstring(gkey(n)) && rawtsvalue(gkey(n)) == key)
      return gval(n);
    else
      n = gnext(n);
  } while (n);
  return luaO_nilobject;
}

// OFFSET: 0x0043375E
// FUNCTION: fn_01530
static int unbound_search(Table *t, unsigned int j) {
  unsigned int i = j;
  j++;
  while (!ttisnil(luaH_getnum(t, j))) {
    i = j;
    j *= 2;
    if (j > cast(unsigned int, MAX_INT)) {
      i = 1;
      while (!ttisnil(luaH_getnum(t, i)))
        i++;
      return i - 1;
    }
  }
  while (j - i > 1) {
    unsigned int m = (i + j) / 2;
    if (ttisnil(luaH_getnum(t, m)))
      j = m;
    else
      i = m;
  }
  return i;
}

// OFFSET: 0x00432ED8
// FUNCTION: fn_01514
int luaH_getn(Table *t) {
  unsigned int j = t->sizearray;
  if (j > 0 && ttisnil(&t->array[j - 1])) {
    unsigned int i = 0;
    while (j - i > 1) {
      unsigned int m = (i + j) / 2;
      if (ttisnil(&t->array[m - 1]))
        j = m;
      else
        i = m;
    }
    return i;
  } else if (t->node == dummynode)
    return j;
  else
    return unbound_search(t, j);
}



// OFFSET: 0x00432DFB
// FUNCTION: fn_01512
void luaH_free(lua_State *L, Table *t) {
  if (t->node != dummynode)
    luaM_freearray(L, t->node, sizenode(t), Node);
  luaM_freearray(L, t->array, t->sizearray, TValue);
  luaM_free(L, t);
}



// OFFSET: 0x0043312B
// FUNCTION: fn_01520
TValue *luaH_set(lua_State *L, Table *t, const TValue *key) {
  const TValue *p = luaH_get(t, key);
  t->flags = 0;
  if (p != luaO_nilobject)
    return cast(TValue *, p);
  else {
    if (ttisnil(key))
      luaG_runerror(L, "table index is nil");
    else if (ttisnumber(key) && luai_numisnan(nvalue(key)))
      luaG_runerror(L, "table index is NaN");
    return newkey(L, t, key);
  }
}

// OFFSET: 0x0043318B
// FUNCTION: fn_01521
TValue *luaH_setnum(lua_State *L, Table *t, int key) {
  const TValue *p = luaH_getnum(t, key);
  if (p != luaO_nilobject)
    return cast(TValue *, p);
  else {
    TValue k;
    k.value.n = cast_num(key);
    k.tt = LUA_TNUMBER;
    return newkey(L, t, &k);
  }
}

// OFFSET: 0x004331CE
// FUNCTION: fn_01522
TValue *luaH_setstr(lua_State *L, Table *t, TString *key) {
  const TValue *p = luaH_getstr(t, key);
  if (p != luaO_nilobject)
    return cast(TValue *, p);
  else {
    TValue k;
    k.value.gc = obj2gco(key);
    k.tt = LUA_TSTRING;
    return newkey(L, t, &k);
  }
}

// INLINED
static __forceinline Node *getfreepos(Table *t) {
  while (t->lastfree-- > t->node) {
    if (ttisnil(gkey(t->lastfree)))
      return t->lastfree;
  }
  return NULL;
}

// OFFSET: 0x0043328A
// FUNCTION: fn_01524
TValue *newkey(lua_State *L, Table *t, const TValue *key) {
  Node *mp = mainposition(t, key);
  if (!ttisnil(gval(mp)) || mp == dummynode) {
    Node *othern;
    Node *n = getfreepos(t);
    if (n == NULL) {
      rehash(L, t, key);
      return luaH_set(L, t, key);
    }
    othern = mainposition(t, key2tval(mp));
    if (othern != mp) {
      while (gnext(othern) != mp)
        othern = gnext(othern);
      gnext(othern) = n;
      *n = *mp;
      gnext(mp) = NULL;
      setnilvalue(gval(mp));
    } else {
      gnext(n) = gnext(mp);
      gnext(mp) = n;
      mp = n;
    }
  }
  gkey(mp)->value = key->value;
  gkey(mp)->tt = key->tt;
  luaC_barriert(L, t, key);
  return gval(mp);
}

// OFFSET: 0x00432D21
// FUNCTION: fn_01510
static int findindex(lua_State *L, Table *t, TValue *key) {
  int i;
  if (ttisnil(key))
    return -1;
  i = arrayindex(key);
  if (0 < i && i <= t->sizearray)
    return i - 1;
  else {
    Node *n = mainposition(t, key);
    do {
      if (luaO_rawequalObj(key2tval(n), key) ||
          (ttype(gkey(n)) == LUA_TDEADKEY && iscollectable(key) &&
           gcvalue(gkey(n)) == gcvalue(key)))
        return cast_int(n - gnode(t, 0)) + t->sizearray;
      else
        n = gnext(n);
    } while (n);
    luaG_runerror(L, "invalid key to 'next'");
    return 0;
  }
}


// OFFSET: 0x00433102
// FUNCTION: fn_01519
void luaH_resizearray(lua_State *L, Table *t, int nasize) {
  resize(L, t, nasize, t->node == dummynode ? 0 : sizenode(t));
}



// OFFSET: 0x00433651
// FUNCTION: fn_01528
static void setarrayvector(lua_State *L, Table *t, int size) {
  int i;
  luaM_reallocvector(L, t->array, t->sizearray, size, TValue);
  for (i = t->sizearray; i < size; i++)
    setnilvalue(&t->array[i]);
  t->sizearray = size;
}

// OFFSET: 0x004336B6
// FUNCTION: fn_01529
static void setnodevector(lua_State *L, Table *t, int size) {
  int i;
  int lsize;
  if (size == 0) {
    t->node = dummynode;
    lsize = 0;
  } else {
    lsize = ceillog2(size);
    if (lsize > MAXBITS)
      luaG_runerror(L, "table overflow");
    size = twoto(lsize);
    t->node = luaM_newvector(L, size, Node);
    for (i = 0; i < size; i++) {
      Node *n = gnode(t, i);
      gnext(n) = NULL;
      setnilvalue(gkey(n));
      setnilvalue(gval(n));
    }
  }
  t->lsizenode = cast_byte(lsize);
  t->lastfree = gnode(t, size);
}

// OFFSET: 0x00433512
// FUNCTION: fn_01527
void resize(lua_State *L, Table *t, int nasize, int nhsize) {
  int i;
  int oldasize = t->sizearray;
  int oldhsize = t->lsizenode;
  Node *nold = t->node;
  if (nasize > oldasize)
    setarrayvector(L, t, nasize);
  setnodevector(L, t, nhsize);
  if (nasize < oldasize) {
    t->sizearray = nasize;
    for (i = nasize; i < oldasize; i++) {
      if (!ttisnil(&t->array[i]))
        setobj2t(L, luaH_setnum(L, t, i + 1), &t->array[i]);
    }
    luaM_reallocvector(L, t->array, oldasize, nasize, TValue);
  }
  for (i = twoto(oldhsize) - 1; i >= 0; i--) {
    Node *old = nold + i;
    if (!ttisnil(gval(old)))
      setobj2t(L, luaH_set(L, t, key2tval(old)), gval(old));
  }
  if (nold != dummynode)
    luaM_freearray(L, nold, twoto(oldhsize), Node);
}

// OFFSET: 0x00432FDC
// FUNCTION: fn_01517
Table *luaH_new(lua_State *L, int narray, int nhash) {
  Table *t = luaM_new(L, Table);
  luaC_link(L, obj2gco(t), LUA_TTABLE);
  t->metatable = NULL;
  t->flags = cast_byte(~0);
  t->array = NULL;
  t->sizearray = 0;
  t->lsizenode = 0;
  t->node = cast(Node *, dummynode);
  setarrayvector(L, t, narray);
  setnodevector(L, t, nhash);
  return t;
}

// OFFSET: 0x00433033
// FUNCTION: fn_01518
int luaH_next(lua_State *L, Table *t, StkId key) {
  int i = findindex(L, t, key);
  for (i++; i < t->sizearray; i++) {
    if (!ttisnil(&t->array[i])) {
      setnvalue(key, cast_num(i + 1));
      setobj2s(L, key + 1, &t->array[i]);
      return 1;
    }
  }
  for (i -= t->sizearray; i < sizenode(t); i++) {
    if (!ttisnil(gval(gnode(t, i)))) {
      setobj2s(L, key, key2tval(gnode(t, i)));
      setobj2s(L, key + 1, gval(gnode(t, i)));
      return 1;
    }
  }
  return 0;
}

// INLINED
static __forceinline int computesizes(int nums[], int *narray) {
  int i;
  int twotoi;
  int a = 0;
  int na = 0;
  int n = 0;
  for (i = 0, twotoi = 1; twotoi / 2 < *narray; i++, twotoi *= 2) {
    if (nums[i] > 0) {
      a += nums[i];
      if (a > twotoi / 2) {
        n = twotoi;
        na = a;
      }
    }
    if (a == *narray)
      break;
  }
  *narray = n;
  return na;
}

// INLINED
static __forceinline int numusehash(const Table *t, int *nums, int *pnasize) {
  int totaluse = 0;
  int ause = 0;
  int i = sizenode(t);
  while (i--) {
    Node *n = &t->node[i];
    if (!ttisnil(gval(n))) {
      ause += countint(key2tval(n), nums);
      totaluse++;
    }
  }
  *pnasize += ause;
  return totaluse;
}

// OFFSET: 0x004333DC
// FUNCTION: fn_01526
void rehash(lua_State *L, Table *t, const TValue *ek) {
  int nasize;
  int na;
  int nums[MAXBITS + 1];
  int i;
  int totaluse;
  for (i = 0; i <= MAXBITS; i++)
    nums[i] = 0;
  nasize = numusearray(t, nums);
  totaluse = nasize;
  totaluse += numusehash(t, nums, &nasize);
  nasize += countint(ek, nums);
  totaluse++;
  na = computesizes(nums, &nasize);
  resize(L, t, nasize, totaluse - na);
}
