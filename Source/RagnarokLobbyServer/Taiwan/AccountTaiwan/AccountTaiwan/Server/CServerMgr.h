#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"

#include <hash_map>
#include <string>

class CServer;

class CServerMgr : public NInter, public NObject {
public:
  static CServerMgr* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();
  // INLINED
  static CServerMgr* GetObj() {
    return m_cpSelf;
  }

  /* 000C */ bool m_bOK;
  /* 0010 */ NMessageQueue m_MessageQueue;
  /* 0048 */ stdext::hash_map<std::string, CServer*> m_ServerContainer;

  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual ~CServerMgr();

  CServerMgr();
  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Create();
  void Destroy();
  bool Insert(CServer* in_cpServer);
  void Process();
  bool Start();
  void Stop();
};

static_assert(sizeof(CServerMgr) == 0x6C, "");
