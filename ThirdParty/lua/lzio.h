#ifndef lzio_h
#define lzio_h

#include "lua.h"

typedef struct Mbuffer {
  /* 0000 */ char *buffer;
  /* 0004 */ size_t n;
  /* 0008 */ size_t buffsize;
} Mbuffer;

#endif
