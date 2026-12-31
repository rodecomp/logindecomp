#include "CPeakConcurrentUserDBLogWork.h"
#include <time.h>

// GLOBAL: gl_00107
const char* CPeakConcurrentUserDBLogWork::m_Name = "PeakConcurrentUserDBLogWork";

// OFFSET: 0x0040E399
// FUNCTION: fn_00518
CPeakConcurrentUserDBLogWork::CPeakConcurrentUserDBLogWork() : NAsyncWork(m_Name) {
}

// OFFSET: 0x0040E3F4
// FUNCTION: fn_00519
CPeakConcurrentUserDBLogWork::~CPeakConcurrentUserDBLogWork() {
}

// OFFSET: 0x0040E46A
// FUNCTION: fn_00521
void CPeakConcurrentUserDBLogWork::Set(const int in_SID, const std::string in_ServerName, const int in_UserCount) {
  m_Identity = _time32(nullptr);
  m_SID = in_SID;
  m_ServerName = in_ServerName;
  m_UserCount = in_UserCount;
}
