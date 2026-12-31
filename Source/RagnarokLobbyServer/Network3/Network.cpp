#include <windows.h>
#include <stdio.h>
#include "Network.h"

// GLOBAL: gl_00156
CNetwork* CNetwork::m_cpSelf;

// OFFSET: 0x00470E6F
// FUNCTION: fn_03227
int CNetwork::IPToString(const unsigned long in_IP, char* out_pBuffer) {
  WORD low = LOWORD(in_IP);
  WORD high = HIWORD(in_IP);
  return sprintf(out_pBuffer, "%d.%d.%d.%d", LOBYTE(low), HIBYTE(low), LOBYTE(high), HIBYTE(high));
}
