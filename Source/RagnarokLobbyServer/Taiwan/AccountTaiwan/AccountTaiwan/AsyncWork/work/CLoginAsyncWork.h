#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWork.h"

#include <string>

class CLoginAsyncWork : public NAsyncWork {
public:
  class lCAuthData {
  public:
    /* 0004 */ int m_Result;
    /* 0008 */ unsigned int m_AID;
    /* 000C */ int m_Grade;
    /* 0010 */ int m_IsConfirmed;
    /* 0014 */ int m_GOTPFlag;
    /* 0018 */ std::string m_BlockDate;

    lCAuthData();
    lCAuthData(const lCAuthData& in_Other);
    // OFFSET: 0x0040F41E
    // FUNCTION: fn_00557
    virtual ~lCAuthData() {
    }

    lCAuthData& operator=(const lCAuthData& in_Other);
  };

  static const char* m_Name;

  /* 0028 */ unsigned int m_SessionID;
  /* 002C */ std::string m_ID;
  /* 0044 */ std::string m_Passwd;
  /* 005C */ lCAuthData m_AuthData;
  /* 008C */ char m_UserInfo[0x70];
  /* 00FC */ int m_Result;

  CLoginAsyncWork();
  // INLINED
  void Init() override {
  }
  virtual ~CLoginAsyncWork();
  bool Execute() override;
  void OnResponse() override;

  void Set(const unsigned int in_SessionID, const std::string in_ID, const std::string in_Passwd);
};

static_assert(sizeof(CLoginAsyncWork::lCAuthData) == 0x30, "");
static_assert(sizeof(CLoginAsyncWork) == 0x100, "");
