#include "CUserKickAsyncWork.h"

#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CAccountServerMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/AdminServer/CAdminServer.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/ODBC_open_database_connectivity/NODBCSessionHandler.h"

#include <cstdio>
#include <cstring>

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

// OFFSET: 0x0040FFA0
// FUNCTION: fn_00569
static unsigned int GetAID(const std::string in_ID) {
  NODBCSessionHandler session(g_LoginDSN);

  char id[24] = {};
  _snprintf_s(id, sizeof(id), _TRUNCATE, "%s", in_ID.c_str());
  SQLLEN idLength = std::strlen(id);
  session.BindParameter(1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, sizeof(id), 0, id, sizeof(id), &idLength);

  SQLRETURN result = session.ExecDirect(std::string("{call GetAID(?)}", sizeof("{call GetAID(?)}") - 1));
  if (SQL_SUCCESS != result && SQL_SUCCESS_WITH_INFO != result) {
    if (SQL_NO_DATA != result) {
      CCriticalErrorLog::GetObj()->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\"
          "asyncwork\\work\\cuserkickasyncwork.cpp",
          55, "%s", session.GetErrorString().c_str());
      session.Disconnect();
    }
    return 0;
  }

  unsigned int aid = 0;
  SQLLEN aidLength = 0;
  session.BindCol(1, SQL_C_SLONG, &aid, 0, &aidLength);
  result = session.Fetch();
  if (SQL_SUCCESS != result && SQL_SUCCESS_WITH_INFO != result) {
    if (SQL_NO_DATA != result) {
      CCriticalErrorLog::GetObj()->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\"
          "asyncwork\\work\\cuserkickasyncwork.cpp",
          69, "%s", session.GetErrorString().c_str());
      session.Disconnect();
    }
    return 0;
  }

  return aid;
}

// OFFSET: 0x00410148
// FUNCTION: fn_00570
void CUserKickAsyncWork::Set(const unsigned int in_SessionID, const std::string in_ID) {
  m_Identity = in_SessionID;
  m_SessionID = in_SessionID;
  m_ID = in_ID;
  m_AID = 0;
}

// OFFSET: 0x0041018B
// FUNCTION: fn_00571
void CUserKickAsyncWork::OnResponse() {
  CAdminServer::m_cpSelf->OnUserKick(m_SessionID, m_AID);
}

// OFFSET: 0x0041019D
// FUNCTION: fn_00572
bool CUserKickAsyncWork::Execute() {
  m_AID = GetAID(m_ID);
  return false;
}
