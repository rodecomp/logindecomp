#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/UserServer/CUserServer.h"
#include "CLoginAsyncWork.h"

// GLOBAL: gl_00047
const char* CLoginAsyncWork::m_Name = "LoginAsyncWork";

// OFFSET: 0x0040F367
// FUNCTION: fn_00555
CLoginAsyncWork::lCAuthData::lCAuthData() : m_Result(4) {
}

// OFFSET: 0x0040F30D
// FUNCTION: fn_00554
CLoginAsyncWork::lCAuthData::lCAuthData(const lCAuthData& in_Other)
  : m_Result(in_Other.m_Result),
    m_AID(in_Other.m_AID),
    m_Grade(in_Other.m_Grade),
    m_IsConfirmed(in_Other.m_IsConfirmed),
    m_GOTPFlag(in_Other.m_GOTPFlag),
    m_BlockDate(in_Other.m_BlockDate) {
}

// OFFSET: 0x0040F463
// FUNCTION: fn_00558
CLoginAsyncWork::lCAuthData& CLoginAsyncWork::lCAuthData::operator=(const lCAuthData& in_Other) {
  m_Result = in_Other.m_Result;
  m_AID = in_Other.m_AID;
  m_Grade = in_Other.m_Grade;
  m_IsConfirmed = in_Other.m_IsConfirmed;
  m_GOTPFlag = in_Other.m_GOTPFlag;
  m_BlockDate = in_Other.m_BlockDate;
  return *this;
}

// OFFSET: 0x0040F29B
// FUNCTION: fn_00553
CLoginAsyncWork::CLoginAsyncWork() : NAsyncWork(m_Name) {
}

// OFFSET: 0x0040F39E
// FUNCTION: fn_00556
CLoginAsyncWork::~CLoginAsyncWork() {
}

// OFFSET: 0x0040FD3B
// FUNCTION: fn_00563
void CLoginAsyncWork::Set(const unsigned int in_SessionID, const std::string in_ID, const std::string in_Passwd) {
  m_Identity = in_SessionID;
  m_SessionID = in_SessionID;
  m_ID = in_ID;
  m_Passwd = in_Passwd;
  m_Result = 2;
}

// OFFSET: 0x0040FD9F
// FUNCTION: fn_00564
void CLoginAsyncWork::OnResponse() {
  CUserServer::GetObj()->OnLoginResponse(m_SessionID, m_Result, m_ID, m_AuthData, m_UserInfo);
}
