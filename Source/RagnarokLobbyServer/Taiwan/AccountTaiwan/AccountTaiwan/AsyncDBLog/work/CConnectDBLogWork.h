#pragma once

#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWork.h"

#include <string>

class CConnectDBLogWork : public NAsyncWork {
public:
  static const char* m_Name;

  /* 0028 */ unsigned int m_Type;
  /* 002C */ unsigned int m_AID;
  /* 0030 */ std::string m_ID;
  /* 0048 */ NIPAddr m_IPAddr;

  CConnectDBLogWork();
  // INLINED
  void Init() override {
  }
  virtual ~CConnectDBLogWork();
  bool Execute() override;

  void Set(const unsigned char in_Type, const unsigned int in_AID, const std::string in_ID, const NIPAddr in_IPAddr);
};

static_assert(sizeof(CConnectDBLogWork) == 0x50, "");
