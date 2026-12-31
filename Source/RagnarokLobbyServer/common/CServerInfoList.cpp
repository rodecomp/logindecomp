#include "CServerInfoList.h"
#include "NIPAddr.h"
#include "NUtil.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CAccountServerMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/ODBC_open_database_connectivity/NODBCSessionHandler.h"

#include <cstdio>
#include <cstring>
#include <new>
#include <windows.h>

// GLOBAL: gl_00161
CServerInfoList* CServerInfoList::m_cpSelf = nullptr;

// OFFSET: 0x00424109
// FUNCTION: fn_03294
void CServerInfoList::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}


// OFFSET: 0x00423F61
// FUNCTION: fn_01295
CServerInfoList::CServerInfoList()
  : m_bOK(true),
    m_Result(true, "good",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\cserverinfolist.cpp", 15) {
}

// OFFSET: 0x00423FCA
// FUNCTION: fn_01296
CServerInfoList::~CServerInfoList() {
}

// OFFSET: 0x00424049
// FUNCTION: fn_01298
bool CServerInfoList::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CServerInfoList();
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  ServerInfoResult result = m_cpSelf->fn_01303();
  if (!std::get<0>(result)) {
    MessageBoxA(nullptr, GetResultString(result), "serverinfo init fail", 0);
    if (m_cpSelf != nullptr) {
      delete m_cpSelf;
      m_cpSelf = nullptr;
    }
    return false;
  }

  return true;
}

// OFFSET: 0x00424121
// FUNCTION: fn_01299
std::string CServerInfoList::fn_01299(const int in_nSID) {
  for (std::vector<SSERVERINFO>::iterator iter = m_ServerInfoList.begin(); iter != m_ServerInfoList.end(); ++iter) {
    if (iter->m_nSID == in_nSID) {
      return std::string(iter->m_szName);
    }
  }
  return std::string("unknown");
}

// OFFSET: 0x00424179
// FUNCTION: fn_01300
int CServerInfoList::GetSID(unsigned long in_dwIP, int in_nType) {
  int nSID = 0;
  int nSize = m_ServerInfoList.size();
  for (int i = 0; i < nSize; ++i) {
    if (m_ServerInfoList[i].m_dwIP == in_dwIP ||
        (m_ServerInfoList[i].m_dwPrivateIP != 0 && m_ServerInfoList[i].m_dwPrivateIP == in_dwIP)) {
      if (m_ServerInfoList[i].m_nType == 0 || m_ServerInfoList[i].m_nType == in_nType) {
        nSID = m_ServerInfoList[i].m_nSID;
      }
    }
  }
  return nSID;
}

// OFFSET: 0x004241C8
// FUNCTION: fn_01301
std::vector<SSERVERINFO> CServerInfoList::GetServerInfoList(int in_nType, int in_nDestinationOneSID) {
  std::vector<SSERVERINFO> result;
  for (std::vector<SSERVERINFO>::iterator iter = m_ServerInfoList.begin(); iter != m_ServerInfoList.end(); ++iter) {
    if (iter->m_nType == in_nType && iter->m_nDestinationOneSID == in_nDestinationOneSID) {
      result.push_back(*iter);
    }
  }
  return result;
}

// OFFSET: 0x00424228
// FUNCTION: fn_01302
int CServerInfoList::GetServerInfo(SSERVERINFO* out_pServerInfo, int in_nSID) {
  for (int i = 0; i < static_cast<int>(m_ServerInfoList.size()); ++i) {
    if (m_ServerInfoList[i].m_nSID == in_nSID) {
      *out_pServerInfo = m_ServerInfoList[i];
      return 1;
    }
  }
  return 0;
}

// OFFSET: 0x0042426D
// FUNCTION: fn_01303
ServerInfoResult CServerInfoList::fn_01303() {
  NODBCSessionHandler session(g_GlobalDSN);
  SQLRETURN ret = session.ExecDirect("{call GetServerInfo2}");
  if (SQL_SUCCESS != ret && SQL_SUCCESS_WITH_INFO != ret) {
    std::string error = session.GetErrorString();
    if (SQL_NO_DATA != ret) {
      session.Disconnect();
    }
    return ServerInfoResult(false, error, "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\cserverinfolist.cpp", 159);
  }

  struct ServerRow {
    /* 0000 */ int sid;
    /* 0004 */ int type;
    /* 0008 */ int destinationOneSID;
    /* 000C */ int destinationTwoSID;
    /* 0010 */ int port;
    /* 0014 */ int privatePort;
    /* 0018 */ char ip[50];
    /* 004A */ char name[20];
    /* 005E */ char privateIP[50];
  } row;
  static_assert(sizeof(ServerRow) == 0x90, "");

  SQLLEN numberLength = 0;
  SQLLEN destinationOneLength = SQL_NULL_DATA;
  SQLLEN destinationTwoLength = SQL_NULL_DATA;
  SQLLEN stringLength = SQL_NTS;
  session.BindCol(1, SQL_C_SLONG, &row.sid, 0, &numberLength);
  session.BindCol(2, SQL_C_SLONG, &row.type, 0, &numberLength);
  session.BindCol(3, SQL_C_CHAR, row.ip, sizeof(row.ip), &stringLength);
  session.BindCol(4, SQL_C_SLONG, &row.port, 0, &numberLength);
  session.BindCol(5, SQL_C_SLONG, &row.destinationOneSID, 0, &destinationOneLength);
  session.BindCol(6, SQL_C_SLONG, &row.destinationTwoSID, 0, &destinationTwoLength);
  session.BindCol(7, SQL_C_CHAR, row.name, sizeof(row.name), &stringLength);
  session.BindCol(8, SQL_C_CHAR, row.privateIP, sizeof(row.privateIP), &stringLength);
  session.BindCol(9, SQL_C_SLONG, &row.privatePort, 0, &numberLength);

  for (;;) {
    SecureZeroMemory(&row, sizeof(row));
    ret = session.Fetch();
    if (SQL_NO_DATA == ret) {
      break;
    }
    if (SQL_SUCCESS != ret && SQL_SUCCESS_WITH_INFO != ret) {
      std::string error = session.GetErrorString();
      session.Disconnect();
      return ServerInfoResult(false, error, "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\cserverinfolist.cpp", 200);
    }

    SSERVERINFO info = {};
    info.m_nSID = row.sid;
    info.m_nType = row.type;
    info.m_dwIP = NIPAddr(row.ip);
    _snprintf_s(info.m_szIP, sizeof(info.m_szIP), _TRUNCATE, "%s", row.ip);
    info.m_nPort = row.port;
    info.m_nDestinationOneSID = row.destinationOneSID;
    info.m_nDestinationTwoSID = row.destinationTwoSID;
    _snprintf_s(info.m_szName, sizeof(info.m_szName), _TRUNCATE, "%s", row.name);
    info.m_dwPrivateIP = NIPAddr(row.privateIP);
    _snprintf_s(info.m_szPrivateIP, sizeof(info.m_szPrivateIP), _TRUNCATE, "%s", row.privateIP);
    info.m_nPrivatePort = row.privatePort;
    m_ServerInfoList.push_back(info);
  }
  return ServerInfoResult(true, "good", "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\cserverinfolist.cpp", 218);
}
