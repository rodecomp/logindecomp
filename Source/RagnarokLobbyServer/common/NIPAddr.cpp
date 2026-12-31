#include "NIPAddr.h"
#include <winsock2.h>
#include <map>
#include <stdio.h>

// OFFSET: 0x00420E6A
// FUNCTION: fn_01128
NIPAddr::NIPAddr(const unsigned long in_IP) : m_IPAddr(in_IP) {
}

// OFFSET: 0x00420E7F
// FUNCTION: fn_01129
NIPAddr::NIPAddr(const std::string in_IP) {
  SetIPAddr(in_IP);
}

// OFFSET: 0x00420ED3
// FUNCTION: fn_01130
NIPAddr::NIPAddr() : m_IPAddr(0) {
}

// OFFSET: 0x00420F48
// FUNCTION: fn_01132
inline NIPAddr::~NIPAddr() {
}

// OFFSET: 0x00420F4F
// FUNCTION: fn_01133
const char* NIPAddrcnv(const NIPAddr in_IPAddr) {
  struct IPBuffer {
    /* 0000 */ char m_Buffer[16];
  };

  // GLOBAL: gl_00150
  static std::map<int, IPBuffer> ipBuffers;
  char* buffer = ipBuffers[reinterpret_cast<int>(GetCurrentThread())].m_Buffer;
  in_addr addr;
  addr.s_addr = in_IPAddr;
  _snprintf_s(buffer, 16, _TRUNCATE, "%s", inet_ntoa(addr));
  return buffer;
}

// OFFSET: 0x0042106F
// FUNCTION: fn_01134
void NIPAddr::SetIPAddr(const std::string in_IP) {
  m_IPAddr = inet_addr(in_IP.c_str());
}
