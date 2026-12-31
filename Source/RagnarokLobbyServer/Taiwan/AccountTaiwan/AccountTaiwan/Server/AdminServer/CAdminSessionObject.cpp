#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/CharacterServer/CCharacterServer.h"
#include "CAdminServerFileLog.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NPacketHandler.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CEnterTraceLog.h"

#include <memory>
#include <set>
#include <tuple>
#include <windows.h>

class NStreamObject {
public:
  /* 0000 */ char unknown_0000[0x140FC];
  /* 140FC */ int m_pendingRecv;
  /* 14100 */ int m_pendingSend;

  void CloseSync(const char* in_pSourceFileName, int in_SourceLineNum);
  bool Send(const char* in_pBuffer, const int in_Bytes);
};

class CAdminSessionObject;

class CAdminSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CAdminSessionObject* m_cpSession;
  /* 000C */ DWORD m_LastPacketTime;

  unsigned int GetObjectID() override;
  int Process() override;
  void fn_00515();
};

template <typename T>
class NSchedulerTask {
public:
  /* 0004 */ unsigned int m_Identity;
  /* 0008 */ unsigned long m_Time;

  virtual bool operator()(T* in_cpObject) = 0;

  // INLINED
  unsigned long GetTime() const {
    return m_Time;
  }
};

template <typename T>
class NScheduler {
public:
  struct lcTaskCompare {
    // INLINED
    __forceinline bool operator()(const std::shared_ptr<NSchedulerTask<T>>& in_lhs, const std::shared_ptr<NSchedulerTask<T>>& in_rhs) const {
      return in_lhs->GetTime() < in_rhs->GetTime();
    }
  };

  /* 0004 */ std::multiset<std::shared_ptr<NSchedulerTask<T>>, lcTaskCompare> m_Tasks;

  virtual ~NScheduler();

  // FOLDED: fn_00687
  void AddTask(const std::shared_ptr<NSchedulerTask<T>>& in_Task) {
    if (in_Task) {
      m_Tasks.insert(in_Task);
    }
  }
  bool Process(T* in_cpObject);
};

class CAdminSessionObject {
public:
  class lcProcessStep {
  public:
    /* 0004 */ int m_Step;
    /* 0008 */ unsigned long m_StepTime;

    virtual ~lcProcessStep();
  };

  /* 0004 */ char unknown_0004[0x24];
  /* 0028 */ lcProcessStep m_ProcessStep;
  /* 0034 */ CAdminSessionObjectPacketHandler m_PacketHandler;
  /* 0044 */ NStreamObject* m_cpStreamObject;
  /* 0048 */ NScheduler<CAdminSessionObject> m_Scheduler;
  /* 0054 */ NMessageQueue m_MessageQueue;
  /* 008C */ NIPAddr m_IPAddr;
  /* 0094 */ char unknown_0094[0x4];
  /* 0098 */ unsigned long m_DisconnectTime;
  /* 009C */ unsigned int m_IdentityKey;
  /* 00A0 */ unsigned long m_LastSendTime;

  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual ~CAdminSessionObject();
  virtual void AddDisconnectReqCnt(const char* in_pSourceFileName, const int in_SourceLineNum) = 0;
  virtual int GetDisconnectReqCnt() = 0;

  // FOLDED: fn_00621
  NIPAddr GetIPAddr() {
    return m_IPAddr;
  }
  bool fn_00690();
  void OnUserKick(const unsigned int in_AID);
  void MessageProcess();
  void CloseProcess();
  bool Send(const char* in_pBuffer, const int in_Bytes);
};

// OFFSET: 0x00412B48
// FUNCTION: fn_00688
void CAdminSessionObject::MessageProcess() {
  if (WaitForSingleObject(this->m_MessageQueue.m_hSemaphore, 0) == WAIT_OBJECT_0) {
    auto ret = this->m_MessageQueue.Get();
    if (std::get<0>(ret) == true && std::get<1>(ret) == 0x20000 && this->m_ProcessStep.m_Step == 1) {
      this->AddDisconnectReqCnt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp",
        0x99);
    }
  }
}

// OFFSET: 0x00412C9E
// FUNCTION: fn_00691
void CAdminSessionObject::CloseProcess() {
  switch (m_ProcessStep.m_Step) {
  case 2:
    m_Scheduler.m_Tasks.clear();
    m_cpStreamObject->CloseSync(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp", 0xB6);
    m_ProcessStep.m_Step = 3;
    m_ProcessStep.m_StepTime = timeGetTime();
    break;
  case 3:
    if (m_cpStreamObject->m_pendingSend + m_cpStreamObject->m_pendingRecv <= 0) {
      m_ProcessStep.m_Step = 4;
      m_ProcessStep.m_StepTime = timeGetTime();
    } else if (m_ProcessStep.m_StepTime + 10000 < timeGetTime()) {
      CEnterTraceLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp", 0xC4,
        "IOCP\xBF\xA1 \xC0\xA7\xC0\xD3\xB5\xC8 \xC0\xDB\xBE\xF7\xC0\xCC \xB8\xB6\xB9\xAB\xB8\xAE \xB5\xC7\xC1\xF6 \xBE\xCA\xBE\xD2\xB4\xD9(%d)",
        m_cpStreamObject->m_pendingSend + m_cpStreamObject->m_pendingRecv);
      m_ProcessStep.m_Step = 4;
      m_ProcessStep.m_StepTime = timeGetTime();
    }
    break;
  case 4:
    if (timeGetTime() - m_ProcessStep.m_StepTime >= 3000) {
      m_PacketHandler.fn_00515();
      m_ProcessStep.m_Step = 0;
      m_ProcessStep.m_StepTime = timeGetTime();
    }
    break;
  }
}
// OFFSET: 0x00412B98
// FUNCTION: fn_00689
template <>
bool NScheduler<CAdminSessionObject>::Process(CAdminSessionObject* in_cpObject) {
  auto iter = this->m_Tasks.begin();
  if (iter == this->m_Tasks.end()) {
    return false;
  }

  bool result = false;
  std::shared_ptr<NSchedulerTask<CAdminSessionObject>> task = *iter;
  if (task->GetTime() <= timeGetTime()) {
    this->m_Tasks.erase(iter);
    if (!(*task)(in_cpObject)) {
      AddTask(task);
    }
    result = true;
  }
  return result;
}

// OFFSET: 0x00412D7A
// FUNCTION: fn_00692
void CAdminSessionObject::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  this->m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x00412D86
// FUNCTION: fn_00693
bool CAdminSessionObject::Send(const char* in_pBuffer, const int in_Bytes) {
  if (this->m_ProcessStep.m_Step == 1) {
    this->m_LastSendTime = timeGetTime();
    return this->m_cpStreamObject->Send(in_pBuffer, in_Bytes);
  }
  return false;
}

// OFFSET: 0x00412C25
// FUNCTION: fn_00690
bool CAdminSessionObject::fn_00690() {
  MessageProcess();
  m_Scheduler.Process(this);

  if (m_ProcessStep.m_Step == 1) {
    if (GetDisconnectReqCnt() == 0) {
      m_PacketHandler.Process();
      if (m_DisconnectTime != 0 && m_DisconnectTime < timeGetTime()) {
        AddDisconnectReqCnt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
          "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp", 72);
      }
    } else {
      m_ProcessStep.m_Step = 2;
      m_ProcessStep.m_StepTime = timeGetTime();
    }
  } else if (m_ProcessStep.m_Step != 0) {
    CloseProcess();
  }
  return m_ProcessStep.m_Step != 0;
}

// OFFSET: 0x00412DB5
// FUNCTION: fn_00694
void CAdminSessionObject::OnUserKick(const unsigned int in_AID) {
  if (in_AID == 0) {
    Send("00110021result=reject", 21);
    CAdminServerFileLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp", 221,
        "%s userkick reject : %u", NIPAddrcnv(GetIPAddr()), in_AID);
  } else {
    CCharacterServer::m_cpSelf->SendDisconnect(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp", 226, in_AID, 15);
    Send("00110021result=accept", 21);
    CAdminServerFileLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp", 231,
        "%s userkick accept : %u", NIPAddrcnv(GetIPAddr()), in_AID);
  }
}
