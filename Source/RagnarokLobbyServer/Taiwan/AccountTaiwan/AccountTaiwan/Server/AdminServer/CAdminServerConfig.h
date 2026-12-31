#pragma once

#include <vector>
#include "RagnarokLobbyServer/common/NIPAddr.h"

class CAdminServerConfig {
public:
  static CAdminServerConfig* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();
  // INLINED
  static CAdminServerConfig* GetObj() {
    return m_cpSelf;
  }

  /* 0004 */ bool m_bOK;
  /* 0008 */ NIPAddr m_IPAddr;
  /* 0010 */ int m_port;
  /* 0014 */ std::vector<NIPAddr> m_allowList;

  CAdminServerConfig();
  virtual ~CAdminServerConfig();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  void AddAllow(const NIPAddr in_IPAddr);
  // OFFSET: 0x00411724
  // FUNCTION: fn_00622
  NIPAddr GetIPAddr() const {
    return m_IPAddr;
  }
  void SetListen(const NIPAddr in_IPAddr, const int in_port);
  bool IsAllowed(const NIPAddr& in_IPAddr);
};

static_assert(sizeof(CAdminServerConfig) == 0x20, "");
