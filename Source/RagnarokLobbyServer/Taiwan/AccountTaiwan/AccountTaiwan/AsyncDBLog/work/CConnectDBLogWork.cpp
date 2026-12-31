#include "CConnectDBLogWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CAccountServerMgr.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/ODBC_open_database_connectivity/NODBCSessionHandler.h"
#include <stdio.h>
#include <time.h>
#include <new>

// GLOBAL: gl_00106
const char* CConnectDBLogWork::m_Name = "ConnectDBLogWork";

struct MyConnectDBLogWork : CConnectDBLogWork {
  CConnectDBLogWork* Delete(unsigned char flag);
};

struct MyAsyncWork : NAsyncWork {
  NAsyncWork* Delete(unsigned char flag);
};

struct MyRecycleObject : NRecycleObject {
  NRecycleObject* Delete(unsigned char flag) noexcept;
};

// OFFSET: 0x0040DEAB
// FUNCTION: fn_00505
CConnectDBLogWork::CConnectDBLogWork() : NAsyncWork(m_Name) {
}

// OFFSET: 0x0040E0B4
// FUNCTION: fn_00511
CConnectDBLogWork* MyConnectDBLogWork::Delete(unsigned char flag) {
  this->CConnectDBLogWork::~CConnectDBLogWork();
  if (flag & 1) {
    ::operator delete(this, sizeof(CConnectDBLogWork));
  }
  return this;
}

// OFFSET: 0x0040E0D6
// FUNCTION: fn_00512
NAsyncWork* MyAsyncWork::Delete(unsigned char flag) {
  this->NAsyncWork::~NAsyncWork();
  if (flag & 1) {
    ::operator delete(this, sizeof(NAsyncWork));
  }
  return this;
}

// OFFSET: 0x0040E0F8
// FUNCTION: fn_00513
NRecycleObject* MyRecycleObject::Delete(unsigned char flag) noexcept {
  this->NRecycleObject::~NRecycleObject();
  if (flag & 1) {
    ::operator delete(this, sizeof(NRecycleObject));
  }
  return this;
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

// OFFSET: 0x0040E1B6
// FUNCTION: fn_00516
bool CConnectDBLogWork::Execute() {
  NODBCSessionHandler session(g_ConnectLogDSN);
  const auto identity = m_Identity;
  __time32_t timestamp = static_cast<__time32_t>(identity);
  char id[24] = {};
  _snprintf_s(id, sizeof(id), _TRUNCATE, "%s", m_ID.c_str());
  char ipAddr[18] = {};
  _snprintf_s(ipAddr, sizeof(ipAddr), _TRUNCATE, "%s", NIPAddrcnv(m_IPAddr));

  SQLLEN textLength = SQL_NTS;
  SQLLEN numberLength = 0;
  session.BindParameter(1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &m_Type, 0, &numberLength);
  session.BindParameter(2, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &timestamp, 0, &numberLength);
  session.BindParameter(3, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &m_AID, 0, &numberLength);
  session.BindParameter(4, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, sizeof(id), 0, id, sizeof(id), &textLength);
  session.BindParameter(5, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, sizeof(ipAddr), 0, ipAddr, sizeof(ipAddr), &textLength);

  SQLRETURN result = session.ExecDirect(std::string("{ call usp_connectlog_insert( ?, ?, ?, ?, ? ) }", sizeof("{ call usp_connectlog_insert( ?, ?, ?, ?, ? ) }") - 1));
  if (SQL_SUCCESS != result && SQL_SUCCESS_WITH_INFO != result && SQL_NO_DATA != result) {
    CCriticalErrorLog::GetObj()->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\"
        "asyncdblog\\work\\cconnectdblogwork.cpp",
        58, "%s", session.GetErrorString().c_str());
    session.Disconnect();
  }
  return false;
}
