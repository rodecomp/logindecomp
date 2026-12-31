#include "CConnectDBLogWork.h"
#include <time.h>

// GLOBAL: gl_00106
const char* CConnectDBLogWork::m_Name = "ConnectDBLogWork";

// OFFSET: 0x0040DEAB
// FUNCTION: fn_00505
CConnectDBLogWork::CConnectDBLogWork() : NAsyncWork(m_Name) {
}

// OFFSET: 0x0040E152
// FUNCTION: fn_00514
void CConnectDBLogWork::Set(const unsigned char in_Type, const unsigned int in_AID, const std::string in_ID, const NIPAddr in_IPAddr) {
  m_Identity = _time32(nullptr);
  m_Type = in_Type;
  m_AID = in_AID;
  m_ID = in_ID;
  m_IPAddr = in_IPAddr;
}
