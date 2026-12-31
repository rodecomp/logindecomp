#pragma once

#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/CServer.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"

#include <map>
#include <string>

class CAdminServerAcceptThread;
class CAdminSessionObject;
class CAdminSessionObjectMgr;

class CAdminServer : public CServer {
public:
  static CAdminServer* m_cpSelf;

  static bool CreateInstance();

  /* 0024 */ bool m_bOK;
  /* 0028 */ NMessageQueue m_MessageQueue;
  /* 0060 */ CAdminServerAcceptThread* m_cpAcceptThread;
  /* 0064 */ CAdminSessionObjectMgr* m_cpSessionPool;
  /* 0068 */ std::map<__int64, CAdminSessionObject*> m_SessionContainer;
  /* 0070 */ int m_SessionCount;

  CAdminServer(const std::string in_Name, const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt);
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual ~CAdminServer();
  virtual bool Start();
  virtual void Stop();
  virtual void Process();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Create(const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt);
  void Destroy();
  void ProcessMessage();
  void OnAccept(const unsigned int in_Socket, const unsigned long in_IP);
  CAdminSessionObject* GetSessionObject(const unsigned int in_IdentityKey);
  void OnUserKick(const unsigned int in_IdentityKey, const unsigned int in_AID);
};

static_assert(sizeof(CAdminServer) == 0x74, "");
