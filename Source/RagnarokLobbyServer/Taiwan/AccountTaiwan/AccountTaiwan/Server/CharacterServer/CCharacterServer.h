#pragma once

#include <winsock2.h>
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/CServer.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"

#include <map>
#include <string>

class CCharacterServerAcceptThread;
class CCharacterSessionObject;
class CCharacterSessionObjectMgr;

class CCharacterServer : public CServer {
public:
  enum {
    MSG_ACCEPT = 0xCB0000,
  };

  static CCharacterServer* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0024 */ bool m_bOK;
  /* 0028 */ NMessageQueue m_MessageQueue;
  /* 0060 */ CCharacterServerAcceptThread* m_cpAcceptThread;
  /* 0064 */ CCharacterSessionObjectMgr* m_cpSessionObjectMgr;
  /* 0068 */ std::map<__int64, CCharacterSessionObject*> m_SessionObjectContainer;
  /* 0070 */ int m_SessionCount;

  CCharacterServer(const std::string in_Name, const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt);
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual ~CCharacterServer();
  virtual bool Start();
  virtual void Stop();
  virtual void Process();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  void BroadCast(const void* in_pData, const unsigned int in_Len);
  bool Create(const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt);
  void Destroy();
  void ProcessMessage();
  void fn_00736(const SOCKET in_Socket, const unsigned long in_IP);
  bool Send(const int in_SID, const void* in_pData, const unsigned int in_Len);
  void SendDisconnect(const char* in_pSourceFileName, const int in_SourceLineNum, const unsigned int in_AID, const unsigned char in_Reason);
};

static_assert(sizeof(CCharacterServer) == 0x74, "");
