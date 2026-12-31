#pragma once

#include "RagnarokLobbyServer/common/CServerInfoList.h"

#include <map>
#include <vector>

#pragma pack(push, 1)
struct SERVER_ADDR {
  /* 0000 */ unsigned long ip;
  /* 0004 */ short port;
  /* 0006 */ unsigned char name[20];
  /* 001A */ unsigned short usercount;
  /* 001C */ unsigned short state;
  /* 001E */ unsigned short property;
  /* 0020 */ int unknown;
};
#pragma pack(pop)

class CCharacterServerInfo {
public:
  struct lcData {
    /* 0000 */ int m_nSID;
    /* 0004 */ int m_nUserCount;
    /* 0008 */ unsigned long m_dwIP;
    /* 000C */ short m_nPort;
    /* 000E */ char m_szName[20];
    /* 0022 */ unsigned short m_wState;
    /* 0024 */ unsigned short m_wProperty;
  };

  static CCharacterServerInfo* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;
  /* 0008 */ std::map<int, lcData> m_Container;

  CCharacterServerInfo();
  virtual ~CCharacterServerInfo();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }

  void Insert(const SSERVERINFO& in_ServerInfo);
  std::vector<SERVER_ADDR> GetServerList();
  void SetUserCount(const int in_nSID, const int in_nUserCount);
};
