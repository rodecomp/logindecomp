#pragma once

#include "CAsyncDBLogRecycleObjectPoolMgr.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWorkMgr.h"

#include <string>

class CAsyncDBLogMgr : public NAsyncWorkMgr {
public:
  static CAsyncDBLogMgr* m_cpSelf;

  static bool CreateInstance(const unsigned int in_ThreadNum);
  static void DestroyInstance();
  // INLINED
  static CAsyncDBLogMgr* GetObj() {
    return m_cpSelf;
  }

  /* 0020 */ bool m_bOK;
  /* 0024 */ CAsyncDBLogRecycleObjectPoolMgr m_RecycleObjectPoolMgr;

  CAsyncDBLogMgr(const unsigned int in_ThreadNum);
  virtual ~CAsyncDBLogMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  void AddConnectDBLog(const unsigned char in_Type, const unsigned int in_AID, const std::string in_ID, const NIPAddr in_IPAddr);
  void AddPeakConcurrentUserDBLog(const int in_SID, const std::string in_ServerName, const int in_UserCount);
};

static_assert(sizeof(CAsyncDBLogMgr) == 0x54, "");
