#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>

// OFFSET: 0x00404ECF
// FUNCTION: fn_00177
DWORD GetDWORDIP(const char* ip) {
  int a;
  int b;
  int c;
  int d;
  sscanf(ip, "%d.%d.%d.%d", &a, &b, &c, &d);
  return MAKELONG(MAKEWORD(d, c), MAKEWORD(b, a));
}


// OFFSET: 0x0040520A
// FUNCTION: fn_00182
bool IsPrivateIPAddr(DWORD dwIP) {
  WORD lo = LOWORD(dwIP);
  WORD hi = HIWORD(dwIP);
  DWORD ip = (LOBYTE(lo) << 8) | HIBYTE(lo);
  ip = (ip << 8) | LOBYTE(hi);
  ip = (ip << 8) | HIBYTE(hi);

  DWORD minIP = GetDWORDIP("10.0.0.0");
  DWORD maxIP = GetDWORDIP("10.255.255.255");
  if (ip >= minIP && ip <= maxIP) {
    return true;
  }

  minIP = GetDWORDIP("172.16.0.0");
  maxIP = GetDWORDIP("172.16.255.255");
  if (ip >= minIP && ip <= maxIP) {
    return true;
  }

  minIP = GetDWORDIP("192.168.0.0");
  maxIP = GetDWORDIP("192.168.255.255");
  if (ip >= minIP && ip <= maxIP) {
    return true;
  }

  return false;
}
