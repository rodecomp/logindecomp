#include <ctype.h>
#include <stddef.h>
#include <string.h>

#define uchar(c) ((unsigned char)(c))
#define L_ESC '%'
#define LUA_INTFRMLEN "l"

// OFFSET: 0x00438C49
// FUNCTION: fn_01688
void addintlen(char* form) {
  size_t l = strlen(form);
  char spec = form[l - 1];
  strcpy(form + l - 1, LUA_INTFRMLEN);
  form[l + sizeof(LUA_INTFRMLEN) - 2] = spec;
  form[l + sizeof(LUA_INTFRMLEN) - 1] = '\0';
}

// OFFSET: 0x00438F02
// FUNCTION: fn_01693
const char* lmemfind(const char* s1, size_t l1, const char* s2, size_t l2) {
  if (l2 == 0) {
    return s1;
  } else if (l2 > l1) {
    return NULL;
  } else {
    const char* init;
    l2--;
    l1 = l1 - l2;
    while (l1 > 0 && (init = (const char*)memchr(s1, *s2, l1)) != NULL) {
      init++;
      if (memcmp(init, s2 + 1, l2) == 0) {
        return init - 1;
      } else {
        l1 -= init - s1;
        s1 = init;
      }
    }
    return NULL;
  }
}

// OFFSET: 0x004392D9
// FUNCTION: fn_01697
int match_class(int c, int cl) {
  int res;
  switch (tolower(cl)) {
    case 'a':
      res = isalpha(c);
      break;
    case 'c':
      res = iscntrl(c);
      break;
    case 'd':
      res = isdigit(c);
      break;
    case 'l':
      res = islower(c);
      break;
    case 'p':
      res = ispunct(c);
      break;
    case 's':
      res = isspace(c);
      break;
    case 'u':
      res = isupper(c);
      break;
    case 'w':
      res = isalnum(c);
      break;
    case 'x':
      res = isxdigit(c);
      break;
    case 'z':
      res = (c == 0);
      break;
    default:
      return (cl == c);
  }
  return (islower(cl) ? res : !res);
}

// OFFSET: 0x004393A7
// FUNCTION: fn_01698
int matchbracketclass(int c, const char* p, const char* ec) {
  int sig = 1;
  if (*(p + 1) == '^') {
    sig = 0;
    p++;
  }
  while (++p < ec) {
    if (*p == L_ESC) {
      p++;
      if (match_class(c, uchar(*p))) {
        return sig;
      }
    } else if ((*(p + 1) == '-') && (p + 2 < ec)) {
      p += 2;
      if (uchar(*(p - 2)) <= c && c <= uchar(*p)) {
        return sig;
      }
    } else if (uchar(*p) == c) {
      return sig;
    }
  }
  return !sig;
}

// OFFSET: 0x00439484
// FUNCTION: fn_01700
ptrdiff_t posrelat(ptrdiff_t pos, size_t len) {
  if (pos < 0) {
    pos += (ptrdiff_t)len + 1;
  }
  return (pos >= 0) ? pos : 0;
}

// OFFSET: 0x0043962D
// FUNCTION: fn_01704
int singlematch(int c, const char* p, const char* ep) {
  switch (*p) {
    case '.':
      return 1;
    case L_ESC:
      return match_class(c, uchar(*(p + 1)));
    case '[':
      return matchbracketclass(c, p, ep - 1);
    default:
      return (uchar(*p) == c);
  }
}
