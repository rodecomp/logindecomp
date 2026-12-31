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

  SQLRETURN result = session.ExecDirect("{call GetServerInfo2}");
  if (SQL_SUCCESS == result || SQL_SUCCESS_WITH_INFO == result) {
    struct {
      int m_nSID;
      int m_nType;
      int m_nDestinationOneSID;
      int m_nDestinationTwoSID;
      int m_nPort;
      int m_nPrivatePort;
      char m_szIP[50];
      char m_szName[20];
      char m_szPrivateIP[50];
    } db;
    SQLLEN length = 0;
    SQLLEN destinationOneLength = -1;
    SQLLEN destinationTwoLength = -1;
    SQLLEN charLength = -3;

    session.BindCol(1, SQL_C_SLONG, &db.m_nSID, 0, &length);
    session.BindCol(2, SQL_C_SLONG, &db.m_nType, 0, &length);
    session.BindCol(3, SQL_C_CHAR, db.m_szIP, sizeof(db.m_szIP), &charLength);
    session.BindCol(4, SQL_C_SLONG, &db.m_nPort, 0, &length);
    session.BindCol(5, SQL_C_SLONG, &db.m_nDestinationOneSID, 0, &destinationOneLength);
    session.BindCol(6, SQL_C_SLONG, &db.m_nDestinationTwoSID, 0, &destinationTwoLength);
    session.BindCol(7, SQL_C_CHAR, db.m_szName, sizeof(db.m_szName), &charLength);
    session.BindCol(8, SQL_C_CHAR, db.m_szPrivateIP, sizeof(db.m_szPrivateIP), &charLength);
    session.BindCol(9, SQL_C_SLONG, &db.m_nPrivatePort, 0, &length);

    while (true) {
      std::memset(&db, 0, sizeof(db));

      result = session.Fetch();
      if (SQL_NO_DATA == result) {
        return ServerInfoResult(true, "good",
            "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\cserverinfolist.cpp", 218);
      }
      if (SQL_SUCCESS != result && SQL_SUCCESS_WITH_INFO != result) {
        break;
      }

      SSERVERINFO info;
      std::memset(&info, 0, sizeof(info));
      info.m_nSID = db.m_nSID;
      info.m_nType = db.m_nType;
      info.m_dwIP = NIPAddr(std::string(db.m_szIP));
      _snprintf_s(info.m_szIP, sizeof(info.m_szIP), _TRUNCATE, "%s", db.m_szIP);
      info.m_nPort = db.m_nPort;
      info.m_nDestinationOneSID = db.m_nDestinationOneSID;
      info.m_nDestinationTwoSID = db.m_nDestinationTwoSID;
      _snprintf_s(info.m_szName, sizeof(info.m_szName), _TRUNCATE, "%s", db.m_szName);
      info.m_dwPrivateIP = NIPAddr(std::string(db.m_szPrivateIP));
      _snprintf_s(info.m_szPrivateIP, sizeof(info.m_szPrivateIP), _TRUNCATE, "%s", db.m_szPrivateIP);
      info.m_nPrivatePort = db.m_nPrivatePort;
      m_ServerInfoList.emplace_back(info);
    }

    std::string error = session.GetErrorString();
    session.Disconnect();
    return ServerInfoResult(false, error,
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\cserverinfolist.cpp", 200);
  }

  std::string error = session.GetErrorString();
  if (SQL_NO_DATA != result) {
    session.Disconnect();
  }
  return ServerInfoResult(false, error,
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\cserverinfolist.cpp", 159);
}
