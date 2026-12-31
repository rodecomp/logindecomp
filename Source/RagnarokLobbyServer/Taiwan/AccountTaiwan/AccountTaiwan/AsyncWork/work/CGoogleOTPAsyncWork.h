#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWork.h"

#include <string>

class CGoogleOTPAsyncWork : public NAsyncWork {
public:
  static const char* m_Name;

  /* 0028 */ unsigned int m_SessionID;
  /* 002C */ std::string m_AccountID;
  /* 0044 */ std::string m_OTPCode;
  /* 005C */ bool m_bSuccess;
  /* 0060 */ std::string m_ResultMsg;

  CGoogleOTPAsyncWork();
  // INLINED
  void Init() override {
  }
  virtual ~CGoogleOTPAsyncWork();
  bool Execute() override;
  void OnResponse() override;

  void Set(const unsigned int in_SessionID, const std::string in_AccountID, const std::string in_OTPCode);
};

static_assert(sizeof(CGoogleOTPAsyncWork) == 0x78, "");
