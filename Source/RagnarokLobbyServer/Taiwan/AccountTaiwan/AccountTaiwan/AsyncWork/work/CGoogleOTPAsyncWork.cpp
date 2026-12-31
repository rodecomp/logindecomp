#include "CGoogleOTPAsyncWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncDBLog/work/CConnectDBLogWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/GoogleOTP/CGoogleOTPHandler.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/UserServer/CUserServer.h"

// GLOBAL: gl_00046
const char* CGoogleOTPAsyncWork::m_Name = "GoogleOTPAsyncWork";

// OFFSET: 0x0040DFBD
// FUNCTION: fn_00508
CConnectDBLogWork::~CConnectDBLogWork() {
}

// OFFSET: 0x0040F05C
// FUNCTION: fn_00547
CGoogleOTPAsyncWork::CGoogleOTPAsyncWork() : NAsyncWork(m_Name) {
}

// OFFSET: 0x0040F0CF
// FUNCTION: fn_00548
CGoogleOTPAsyncWork::~CGoogleOTPAsyncWork() {
}

// OFFSET: 0x0040F160
// FUNCTION: fn_00550
void CGoogleOTPAsyncWork::Set(const unsigned int in_SessionID, const std::string in_AccountID, const std::string in_OTPCode) {
  m_Identity = in_SessionID;
  m_SessionID = in_SessionID;
  m_AccountID = in_AccountID;
  m_OTPCode = in_OTPCode;
  m_bSuccess = false;
}

// OFFSET: 0x0040F1BE
// FUNCTION: fn_00551
void CGoogleOTPAsyncWork::OnResponse() {
  CUserServer::GetObj()->OnGoogleOTPResponse(m_SessionID, m_bSuccess, m_ResultMsg);
}

// OFFSET: 0x0040F206
// FUNCTION: fn_00552
bool CGoogleOTPAsyncWork::Execute() {
  CGoogleOTPHandler handler;
  auto result = handler.Verify(m_AccountID, m_OTPCode);
  m_bSuccess = std::get<0>(result);
  m_ResultMsg = std::get<1>(result);
  return false;
}
