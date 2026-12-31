#include "CConnectDBLogWork.h"

// GLOBAL: gl_00106
const char* CConnectDBLogWork::m_Name = "ConnectDBLogWork";

// OFFSET: 0x0040DEAB
// FUNCTION: fn_00505
CConnectDBLogWork::CConnectDBLogWork() : NAsyncWork(m_Name) {
}
