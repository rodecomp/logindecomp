#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"
#include "NODBCSessionObject.h"
#include <hash_map>
#include <vector>
#include <queue>

class NODBCSessionThread;

class NODBCSessionMgr : public NObject, public NInter {
public:
  using LogFunction = void (*)(const char*, int, const char*);

  class lcSession;

  static NODBCSessionMgr* m_cpSelf;

  static void DestroyInstance();

  /* 000C */ stdext::hash_map<std::string, lcSession> m_SessionMap;
  /* 0030 */ bool m_bOK;
  /* 0034 */ CRITICAL_SECTION m_CS;
  /* 004C */ NMessageQueue m_MessageQueue;
  /* 0084 */ NODBCSessionThread* m_cpThread;
  /* 0088 */ LogFunction m_Log;

  bool Start();
  void Stop();
  void Receive(unsigned int in_Msg, unsigned int in_wParam, unsigned int in_lParam) override;
};

static_assert(sizeof(NODBCSessionMgr) == 0x8C, "");
