#pragma once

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
  static CServerInfoList* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();
  // INLINED
  static CServerInfoList* GetObj() {
    return m_cpSelf;
  }

  /* 0004 */ bool m_bOK;
  /* 0008 */ std::vector<SSERVERINFO> m_ServerInfoList;
  /* 0014 */ ServerInfoResult m_Result;

  virtual ~CServerInfoList();

  CServerInfoList();

  // INLINED
  bool isOK() {
    return m_bOK;
  }

  std::string GetServerName(const int in_nSID);
  ServerInfoResult Init();
  int GetSID(unsigned long in_dwIP, int in_nType);
  std::vector<SSERVERINFO> GetServerInfoList(int in_nType, int in_nDestinationOneSID);
  int GetServerInfo(SSERVERINFO* out_pServerInfo, int in_nSID);
};

static_assert(sizeof(SSERVERINFO) == 0x64, "");
static_assert(sizeof(CServerInfoList) == 0x4C, "");
