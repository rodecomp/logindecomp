#pragma once

#include <winsock2.h>
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NThread.h"

class CAdminServerAcceptThread : public NThread, public NInter, public NObject {
public:
  enum {
    MSG_ACCEPT = 0xCD0000,
    MSG_THREAD_QUIT = 0xCE0000,
  };

  /* 0038 */ const unsigned int m_ParentID;
  /* 003C */ bool m_bOK;
  /* 0040 */ NMessageQueue m_MessageQueue;
  /* 0078 */ NIPAddr m_IPAddr;
  /* 0080 */ int m_Port;
  /* 0084 */ SOCKET m_Socket;

  CAdminServerAcceptThread(const unsigned int in_ParentID, const NIPAddr in_IPAddr, const int in_Port);
  virtual ~CAdminServerAcceptThread();
  virtual unsigned int ThreadFunction();
  virtual void PostThreadQuitMessage();
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Create();
  bool Start();
  void End();
};

static_assert(sizeof(CAdminServerAcceptThread) == 0x88, "");
