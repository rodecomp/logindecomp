#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/UserServer/CUserServer.h"
#include "CLoginAsyncWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CAccountServerMgr.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/ODBC_open_database_connectivity/NODBCSessionHandler.h"

#include <cstdio>
#include <cstring>

// GLOBAL: gl_00047
const char* CLoginAsyncWork::m_Name = "LoginAsyncWork";

struct lCUserInfoData {
  /* 0000 */ int m_Sex;
  /* 0004 */ char m_PersonalNumber[0x19];
  /* 001D */ char m_Email[0x28];
  /* 0045 */ char padding_0045[0x03];
  /* 0048 */ int m_Grade;
  /* 004C */ int m_LastLoginIP;
  /* 0050 */ char m_LastLoginTime[0x1E];
  /* 006E */ char padding_006E[0x02];
};

struct lCUserInfo {
  /* 0000 */ bool m_bOK;
  /* 0004 */ lCUserInfoData m_Data;

  lCUserInfo(const bool in_bOK, const lCUserInfoData& in_Data) : m_bOK(in_bOK), m_Data(in_Data) {
  }
};

static_assert(sizeof(lCUserInfoData) == 0x70, "");
static_assert(sizeof(lCUserInfo) == 0x74, "");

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

// OFFSET: 0x0040F51C
// FUNCTION: fn_00561
static lCUserInfo GetUserInfo(unsigned int in_AID) {
  NODBCSessionHandler session(g_LoginDSN);
  lCUserInfoData data;
  SQLLEN indicator = 0;
  session.BindParameter(1, SQL_PARAM_INPUT, SQL_C_SLONG, SQL_INTEGER, 0, 0, &in_AID, 0, &indicator);
  SQLRETURN ret = session.ExecDirect(std::string("{call GetUserInfo( ? )}", sizeof("{call GetUserInfo( ? )}") - 1));
  if (SQL_SUCCESS != ret && SQL_SUCCESS_WITH_INFO != ret) {
    if (SQL_NO_DATA != ret) {
      CCriticalErrorLog::m_cpSelf->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\"
          "asyncwork\\work\\cloginasyncwork.cpp",
          0xA1, "%s", session.GetErrorString().c_str());
      session.Disconnect();
    }
    return lCUserInfo(false, data);
  }
  SQLLEN strIndicator = SQL_NTS;
  session.BindCol(1, SQL_C_SLONG, &data.m_Sex, 0, &indicator);
  session.BindCol(2, SQL_C_CHAR, data.m_PersonalNumber, 0x19, &strIndicator);
  session.BindCol(3, SQL_C_CHAR, data.m_Email, 0x28, &strIndicator);
  session.BindCol(4, SQL_C_SLONG, &data.m_LastLoginIP, 0, &indicator);
  session.BindCol(5, SQL_C_CHAR, data.m_LastLoginTime, 0x1E, &strIndicator);
  ret = session.Fetch();
  if (SQL_SUCCESS != ret && SQL_SUCCESS_WITH_INFO != ret) {
    if (SQL_NO_DATA != ret) {
      CCriticalErrorLog::m_cpSelf->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\"
          "asyncwork\\work\\cloginasyncwork.cpp",
          0xB3, "%s", session.GetErrorString().c_str());
      session.Disconnect();
    }
    return lCUserInfo(false, data);
  }
  if (data.m_Sex != 1) {
    data.m_Sex = 0;
  }
  return lCUserInfo(true, data);
}

// OFFSET: 0x0040F762
// FUNCTION: fn_00562
static CLoginAsyncWork::lCAuthData AuthenticateUser(const std::string in_ID, const std::string in_Passwd) {
  NODBCSessionHandler session(g_LoginDSN);
  CLoginAsyncWork::lCAuthData authData;
  char id[0x18] = {};
  _snprintf_s(id, sizeof(id), _TRUNCATE, "%s", in_ID.c_str());
  char passwd[0x18] = {};
  _snprintf_s(passwd, sizeof(passwd), _TRUNCATE, "%s", in_Passwd.c_str());
  SQLLEN idLen = strlen(id);
  SQLLEN passwdLen = strlen(passwd);
  session.BindParameter(1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 0x18, 0, id, 0x18, &idLen);
  session.BindParameter(2, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, 0x18, 0, passwd, 0x18, &passwdLen);
  SQLRETURN ret = session.ExecDirect(
      std::string("{call usp_twss_authenticateuser_gotp( ?, ? )}", sizeof("{call usp_twss_authenticateuser_gotp( ?, ? )}") - 1));
  if (SQL_SUCCESS != ret && SQL_SUCCESS_WITH_INFO != ret) {
    if (SQL_NO_DATA != ret) {
      CCriticalErrorLog::m_cpSelf->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\"
          "asyncwork\\work\\cloginasyncwork.cpp",
          0x3B, "%s", session.GetErrorString().c_str());
      session.Disconnect();
    }
    authData.m_Result = 0x20;
    return authData;
  }
  int dbResult = 0;
  SQLLEN intIndicator = 0;
  SQLLEN strIndicator = SQL_NTS;
  char blockDate[0x19] = {};
  char currentDate[0x19] = {};
  session.BindCol(1, SQL_C_SLONG, &authData.m_AID, 0, &intIndicator);
  session.BindCol(2, SQL_C_SLONG, &dbResult, 0, &intIndicator);
  session.BindCol(3, SQL_C_SLONG, &authData.m_Grade, 0, &intIndicator);
  session.BindCol(4, SQL_C_SLONG, &authData.m_IsConfirmed, 0, &intIndicator);
  session.BindCol(5, SQL_C_CHAR, blockDate, 0x19, &strIndicator);
  session.BindCol(6, SQL_C_CHAR, currentDate, 0x19, &strIndicator);
  session.BindCol(7, SQL_C_SLONG, &authData.m_GOTPFlag, 0, &intIndicator);
  ret = session.Fetch();
  if (SQL_SUCCESS != ret && SQL_SUCCESS_WITH_INFO != ret) {
    if (SQL_NO_DATA != ret) {
      CCriticalErrorLog::m_cpSelf->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\"
          "asyncwork\\work\\cloginasyncwork.cpp",
          0x56, "%s", session.GetErrorString().c_str());
      session.Disconnect();
    }
    authData.m_Result = 0x20;
    return authData;
  }
  if (authData.m_AID == 0) {
    authData.m_Result = 0;
    return authData;
  }
  if (dbResult != 1) {
    authData.m_Result = 1;
    return authData;
  }
  if (authData.m_Grade == 99) {
    authData.m_Result = 99;
    return authData;
  }
  if (authData.m_IsConfirmed == 4) {
    if (strcmp(blockDate, currentDate) > 0) {
      authData.m_Result = 6;
      authData.m_BlockDate.assign(blockDate, strlen(blockDate));
      return authData;
    }
    authData.m_IsConfirmed = 3;
    authData.m_Result = 3;
    return authData;
  }
  if (authData.m_IsConfirmed == 110) {
    authData.m_Result = 110;
    return authData;
  }
  if (authData.m_IsConfirmed == 3) {
    authData.m_Result = 3;
    return authData;
  }
  authData.m_Result = 4;
  return authData;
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

// OFFSET: 0x0040FDF3
// FUNCTION: fn_00565
bool CLoginAsyncWork::Execute() {
  m_Result = 1;
  m_AuthData = AuthenticateUser(m_ID, m_Passwd);
  if (m_AuthData.m_Result == 3) {
    lCUserInfo userInfo = GetUserInfo(m_AuthData.m_AID);
    if (userInfo.m_bOK == true) {
      *reinterpret_cast<lCUserInfoData*>(m_UserInfo) = userInfo.m_Data;
      m_Result = 1;
    } else {
      m_Result = 3;
    }
  }
  return false;
}
