#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NThread.h"

class NNetworkWorkThread : public NThread, public NInter, public NObject {
public:
  /* 0038 */ bool m_bOK;
  /* 003C */ NMessageQueue m_messageQueue;

  NNetworkWorkThread();
  virtual ~NNetworkWorkThread();
  virtual unsigned int ThreadFunction();
  virtual void PostThreadQuitMessage();
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);

  bool Start();
  void* ScalarDeletingDestructor(unsigned char flags);
  void* ScalarDeletingDestructor_NInter(unsigned char flags);
  void* ScalarDeletingDestructor_NObject(unsigned char flags);

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(NNetworkWorkThread) == 0x74, "");
