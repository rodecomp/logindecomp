#pragma once

#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/CServer.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"

#include <map>

class CAdminServerAcceptThread;
class CAdminSessionObject;
class NRecycleObjectPoolInter;

class CAdminServer : public CServer {
public:
  static CAdminServer* m_cpSelf;

  /* 0024 */ bool m_bOK;
  /* 0028 */ NMessageQueue m_MessageQueue;
  /* 0060 */ CAdminServerAcceptThread* m_cpAcceptThread;
  /* 0064 */ NRecycleObjectPoolInter* m_cpSessionPool;
  /* 0068 */ std::map<__int64, CAdminSessionObject*> m_SessionContainer;
  /* 0070 */ int m_SessionCount;

  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual ~CAdminServer();
  virtual bool Start();
  virtual void Stop();

  void Destroy();
  CAdminSessionObject* GetSessionObject(const unsigned int in_IdentityKey);
};

static_assert(sizeof(CAdminServer) == 0x74, "");
