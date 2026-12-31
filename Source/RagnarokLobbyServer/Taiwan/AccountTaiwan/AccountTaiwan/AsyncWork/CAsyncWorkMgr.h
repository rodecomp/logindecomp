#pragma once

#include "CAsyncWorkRecycleObjectPoolMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWorkMgr.h"

#include <string>

class CAsyncWorkMgr : public NAsyncWorkMgr {
public:
  static CAsyncWorkMgr* m_cpSelf;

  static bool CreateInstance(const unsigned int in_ThreadNum);
  static void DestroyInstance();
  // INLINED
  static CAsyncWorkMgr* GetObj() {
    return m_cpSelf;
  }

  /* 0020 */ bool m_bOK;
  /* 0024 */ CAsyncWorkRecycleObjectPoolMgr m_RecycleObjectPoolMgr;

  CAsyncWorkMgr(const unsigned int in_ThreadNum);
  virtual ~CAsyncWorkMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  void RequestGoogleOTP(const unsigned int in_SessionID, const std::string in_AccountID, const std::string in_OTPCode);
  void RequestLogin(const unsigned int in_SessionID, const std::string in_ID, const std::string in_Passwd);
  void RequestUserKick(const unsigned int in_SessionID, const std::string in_ID);
};

static_assert(sizeof(CAsyncWorkMgr) == 0x54, "");
