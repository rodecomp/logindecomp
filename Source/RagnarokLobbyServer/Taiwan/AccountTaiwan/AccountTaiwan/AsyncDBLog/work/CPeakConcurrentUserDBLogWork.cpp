#include "CPeakConcurrentUserDBLogWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CAccountServerMgr.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/ODBC_open_database_connectivity/NODBCSessionHandler.h"
#include <stdio.h>
#include <time.h>
#include <new>

struct MyPeakConcurrentUserDBLogWork : CPeakConcurrentUserDBLogWork {
  CPeakConcurrentUserDBLogWork* Delete(unsigned char flag);
};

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

// OFFSET: 0x0040E448
// FUNCTION: fn_00520
CPeakConcurrentUserDBLogWork* MyPeakConcurrentUserDBLogWork::Delete(unsigned char flag) {
  this->CPeakConcurrentUserDBLogWork::~CPeakConcurrentUserDBLogWork();
  if (flag & 1) {
    ::operator delete(this, sizeof(CPeakConcurrentUserDBLogWork));
  }
  return this;
}

// OFFSET: 0x0040E46A
// FUNCTION: fn_00521
void CPeakConcurrentUserDBLogWork::Set(const int in_SID, const std::string in_ServerName, const int in_UserCount) {
  m_Identity = _time32(nullptr);
  m_SID = in_SID;
  m_ServerName = in_ServerName;
  m_UserCount = in_UserCount;
}

// OFFSET: 0x0040E4B7
// FUNCTION: fn_00522
bool CPeakConcurrentUserDBLogWork::Execute() {
  NODBCSessionHandler session(g_UserCountLogDSN);
  const auto identity = m_Identity;
  __time32_t timestamp = static_cast<__time32_t>(identity);
  char serverName[25] = {};
  _snprintf_s(serverName, sizeof(serverName), _TRUNCATE, "%s", m_ServerName.c_str());

  SQLLEN nameLength = SQL_NTS;
  SQLLEN numberLength = 0;
  session.BindParameter(1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &timestamp, 0, &numberLength);
  session.BindParameter(2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &m_SID, 0, &numberLength);
  session.BindParameter(3, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, sizeof(serverName), 0, serverName, sizeof(serverName), &nameLength);
  session.BindParameter(4, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &m_UserCount, 0, &numberLength);

  SQLRETURN result = session.ExecDirect(std::string("{ call usp_usercount_insert( ?, ?, ?, ? ) }", sizeof("{ call usp_usercount_insert( ?, ?, ?, ? ) }") - 1));
  if (SQL_SUCCESS != result && SQL_SUCCESS_WITH_INFO != result && SQL_NO_DATA != result) {
    CCriticalErrorLog::GetObj()->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\"
        "asyncdblog\\work\\cpeakconcurrentuserdblogwork.cpp",
        57, "%s", session.GetErrorString().c_str());
    session.Disconnect();
  }
  return false;
}
