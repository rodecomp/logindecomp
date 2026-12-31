#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWork.h"

#include <string>

class CPeakConcurrentUserDBLogWork : public NAsyncWork {
public:
  static const char* m_Name;

  /* 0028 */ int m_SID;
  /* 002C */ std::string m_ServerName;
  /* 0044 */ int m_UserCount;

  CPeakConcurrentUserDBLogWork();
  // INLINED
  void Init() override {
  }
  virtual ~CPeakConcurrentUserDBLogWork();
  bool Execute() override;

  void Set(const int in_SID, const std::string in_ServerName, const int in_UserCount);
};

static_assert(sizeof(CPeakConcurrentUserDBLogWork) == 0x48, "");
