#pragma once

#include <winsock2.h>
#include "CAdminSessionObjectPacketHandler.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NScheduler.h"

class NStreamObject;

class CAdminSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  class lcProcessStep {
  public:
    /* 0004 */ int m_Step;
    /* 0008 */ unsigned long m_StepTime;

    // OFFSET: 0x004127D4
    // FUNCTION: fn_00671
    lcProcessStep() : m_Step(0), m_StepTime(timeGetTime()) {
    }
    // OFFSET: 0x004129BF
    // FUNCTION: fn_00676
    virtual ~lcProcessStep() {
    }

    // INLINED
    void SetStep(const int in_Step) {
      m_Step = in_Step;
      m_StepTime = timeGetTime();
    }
  };

  /* 0028 */ lcProcessStep m_ProcessStep;
  /* 0034 */ CAdminSessionObjectPacketHandler m_PacketHandler;
  /* 0044 */ NStreamObject* m_cpStreamObject;
  /* 0048 */ NScheduler<CAdminSessionObject> m_Scheduler;
  /* 0054 */ NMessageQueue m_MessageQueue;
  /* 008C */ NIPAddr m_IPAddr;
  /* 0094 */ int m_DisconnectReqCnt;
  /* 0098 */ unsigned long m_DisconnectTime;
  /* 009C */ unsigned int m_IdentityKey;
  /* 00A0 */ unsigned long m_LastSendTime;

  CAdminSessionObject();
  // INLINED
  unsigned int GetIdentityKey() const {
    return m_IdentityKey;
  }
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual ~CAdminSessionObject();
  virtual void AddDisconnectReqCnt(const char* in_pSourceFileName, const int in_SourceLineNum);
  // INLINED
  virtual int GetDisconnectReqCnt() {
    return m_DisconnectReqCnt;
  }
  virtual void Init();

  // FOLDED: fn_00621
  NIPAddr GetIPAddr() {
    return m_IPAddr;
  }
  void Open(NStreamObject* in_cpStreamObject, const unsigned long in_IP);
  bool Process();
  void OnUserKick(const unsigned int in_AID);
  void MessageProcess();
  void CloseProcess();
  bool Send(const char* in_pBuffer, const int in_Bytes);
};

static_assert(sizeof(CAdminSessionObject) == 0xA4, "");
