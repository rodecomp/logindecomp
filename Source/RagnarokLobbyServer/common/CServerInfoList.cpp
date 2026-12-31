#include <string>
#include <tuple>
#include <vector>

struct SSERVERINFO {
  /* 0000 */ int m_nSID;
  /* 0004 */ int m_nType;
  /* 0008 */ unsigned long m_dwIP;
  /* 000C */ char m_szIP[20];
  /* 0020 */ int m_nPort;
  /* 0024 */ int m_nDestinationOneSID;
  /* 0028 */ int m_nDestinationTwoSID;
  /* 002C */ char m_szName[25];
  /* 0048 */ unsigned long m_dwPrivateIP;
  /* 004C */ char m_szPrivateIP[20];
  /* 0060 */ int m_nPrivatePort;
};

using ServerInfoResult = std::tuple<bool, std::string, std::string, int>;

class CServerInfoList {
public:
  /* 0004 */ bool m_bOK;
  /* 0008 */ std::vector<SSERVERINFO> m_ServerInfoList;
  /* 0014 */ ServerInfoResult m_Result;

  virtual ~CServerInfoList();

  CServerInfoList();
  std::string GetServerName(const int in_nSID);
  int GetSID(unsigned long in_dwIP, int in_nType);
  std::vector<SSERVERINFO> GetServerInfoList(int in_nType, int in_nDestinationOneSID);
  int GetServerInfo(SSERVERINFO* out_pServerInfo, int in_nSID);
};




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
