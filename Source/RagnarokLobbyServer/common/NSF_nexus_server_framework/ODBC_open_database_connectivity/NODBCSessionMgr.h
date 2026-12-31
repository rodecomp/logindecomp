#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"
#include "NODBCSessionObject.h"
#include <hash_map>
#include <vector>
#include <deque>

class NODBCSessionThread;

class NODBCSessionMgr : public NObject, public NInter {
public:
  using LogFunction = void (*)(const char*, int, const char*, ...);

  class lcSession {
  public:
    /* 0004 */ const std::string m_strName;
    /* 001C */ const std::string m_strConnectionStr;
    /* 0034 */ const unsigned int m_Count;
    /* 0038 */ std::vector<NODBCSessionObject*> m_Objects;
    /* 0044 */ std::vector<NODBCSessionObject*> m_Connecting;
    /* 0050 */ std::deque<NODBCSessionObject*> m_Available;

    lcSession(const std::string in_Name, const std::string in_ConnectionStr, unsigned int in_Count);
    virtual ~lcSession();
  };

  static NODBCSessionMgr* m_cpSelf;

  static bool CreateInstance(LogFunction in_Log);
  static void DestroyInstance();
  // INLINED
  static NODBCSessionMgr* GetObj() {
    return m_cpSelf;
  }

  /* 000C */ stdext::hash_map<std::string, lcSession> m_SessionMap;
  /* 0030 */ bool m_bOK;
  /* 0034 */ CRITICAL_SECTION m_CS;
  /* 004C */ NMessageQueue m_MessageQueue;
  /* 0084 */ NODBCSessionThread* m_cpThread;
  /* 0088 */ LogFunction m_Log;

  NODBCSessionMgr(LogFunction in_Log);
  bool Create(unsigned int in_Count);
  ~NODBCSessionMgr() override;
  void Destroy();
  std::tuple<bool, std::string, std::string, int> fn_01040(const std::string in_Name, const std::string in_ConnectionStr, const unsigned int in_Count);
  void ProcessMessage();
  NODBCSessionObject* GetSession(const std::string in_Name);
  void PutSession(NODBCSessionObject* in_Object);
  std::tuple<bool, std::string, std::string, int> AddSession(const std::string in_Name, const std::string in_ConnectionStr, unsigned int in_Count);
  bool Start();
  void Stop();
  void Receive(unsigned int in_Msg, unsigned int in_wParam, unsigned int in_lParam) override;
};

static_assert(sizeof(NODBCSessionMgr::lcSession) == 0x64, "");
static_assert(sizeof(NODBCSessionMgr) == 0x8C, "");
