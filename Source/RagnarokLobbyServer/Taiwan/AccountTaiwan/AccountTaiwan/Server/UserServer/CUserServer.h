#pragma once

#include <winsock2.h>
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/work/CLoginAsyncWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/CServer.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"

#include <map>
#include <string>

class CUserServerAcceptThread;
class CUserSessionObject;
class CUserSessionObjectMgr;

class CUserServer : public CServer {
public:
  enum {
    MSG_ACCEPT = 0xC90000,
  };

  static CUserServer* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();
  // INLINED
  static CUserServer* GetObj() {
    return m_cpSelf;
  }

  /* 0024 */ bool m_bOK;
  /* 0028 */ NMessageQueue m_MessageQueue;
  /* 0060 */ CUserServerAcceptThread* m_cpAcceptThread;
  /* 0064 */ CUserSessionObjectMgr* m_cpSessionObjectMgr;
  /* 0068 */ std::map<__int64, CUserSessionObject*> m_SessionObjectContainer;
  /* 0070 */ int m_SessionCount;

  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual ~CUserServer();
  virtual bool Start();
  virtual void Stop();
  virtual void Process();

  CUserServer(const std::string in_Name, const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt);
  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Create(const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt);
  void Destroy();
  CUserSessionObject* FindSession(const unsigned int in_SessionID);
  void OnGoogleOTPResponse(const unsigned int in_SessionID, const bool in_bSuccess, const std::string in_ResultMsg);
  void OnLoginResponse(
      const unsigned int in_SessionID,
      const int in_Result,
      const std::string in_ID,
      const CLoginAsyncWork::lCAuthData& in_AuthData,
      const void* in_pUserInfo);
  void ProcessMessage();
  void fn_00857(const SOCKET in_Socket, const unsigned long in_IP);
};

static_assert(sizeof(CUserServer) == 0x74, "");
