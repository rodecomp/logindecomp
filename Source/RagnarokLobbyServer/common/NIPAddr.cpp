#include "NIPAddr.h"
#include <winsock2.h>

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
NIPAddr::~NIPAddr() {
}

// OFFSET: 0x0042106F
// FUNCTION: fn_01134
void NIPAddr::SetIPAddr(const std::string in_IP) {
  m_IPAddr = inet_addr(in_IP.c_str());
}
