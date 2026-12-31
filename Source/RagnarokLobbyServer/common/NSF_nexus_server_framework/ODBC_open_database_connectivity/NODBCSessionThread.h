#pragma once

#include "NODBCSessionMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NThread.h"

class NODBCSessionThread : public NObject, public NThread, public NInter {
public:
  /* 0038 */ bool m_bOK;
  /* 003C */ NMessageQueue m_MessageQueue;
  /* 0074 */ NODBCSessionMgr::LogFunction m_Log;

  NODBCSessionThread(NODBCSessionMgr::LogFunction in_Log);
  ~NODBCSessionThread() override;
  unsigned int ThreadFunction() override;
  void PostThreadQuitMessage() override;
  bool Start();
  void Stop();
};

static_assert(sizeof(NODBCSessionThread) == 0x78, "");
