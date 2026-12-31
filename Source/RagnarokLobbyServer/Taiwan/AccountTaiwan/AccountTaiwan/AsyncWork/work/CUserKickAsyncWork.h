#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWork.h"

#include <string>

class CUserKickAsyncWork : public NAsyncWork {
public:
  static const char* m_Name;

  /* 0028 */ unsigned int m_SessionID;
  /* 002C */ std::string m_ID;
  /* 0044 */ unsigned int m_AID;

  CUserKickAsyncWork();
  // INLINED
  void Init() override {
  }
  virtual ~CUserKickAsyncWork();
  bool Execute() override;
  void OnResponse() override;

  void Set(const unsigned int in_SessionID, const std::string in_ID);
};

static_assert(sizeof(CUserKickAsyncWork) == 0x48, "");
