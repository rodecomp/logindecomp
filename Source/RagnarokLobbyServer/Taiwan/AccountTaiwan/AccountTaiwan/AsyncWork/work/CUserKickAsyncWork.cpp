#include "CUserKickAsyncWork.h"

// GLOBAL: gl_00087
const char* CUserKickAsyncWork::m_Name = "UserKickAsyncWork";

// OFFSET: 0x0040FEC9
// FUNCTION: fn_00566
CUserKickAsyncWork::CUserKickAsyncWork() : NAsyncWork(m_Name), m_AID(0) {
}

// OFFSET: 0x0040FF2A
// FUNCTION: fn_00567
CUserKickAsyncWork::~CUserKickAsyncWork() {
}

// OFFSET: 0x00410148
// FUNCTION: fn_00570
void CUserKickAsyncWork::Set(const unsigned int in_SessionID, const std::string in_ID) {
  m_Identity = in_SessionID;
  m_SessionID = in_SessionID;
  m_ID = in_ID;
  m_AID = 0;
}
