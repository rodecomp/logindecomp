#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamObject.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncDBLog/CAsyncDBLogMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CEnterTraceLog.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NPacketHandler.h"

#include <windows.h>
#include <memory>
#include <new>
#include <set>
#include <string>
#include <tuple>

class CCharacterSessionObject;

class CCharacterSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CCharacterSessionObject* m_cpSessionObject;
  /* 000C */ DWORD m_dwLastRecvTime;

  CCharacterSessionObjectPacketHandler();
  virtual ~CCharacterSessionObjectPacketHandler();
  unsigned int GetObjectID() override;
  int Process() override;

  void ResetField8();
  void Init(CCharacterSessionObject* in_cpSessionObject);
  void fn_00515();
  // INLINED
  DWORD GetLastRecvTime() { return this->m_dwLastRecvTime; }
};

template <typename T>
class NSchedulerTask {
public:
  /* 0004 */ unsigned int m_Identity;
  /* 0008 */ DWORD m_Time;

  // OFFSET: 0x004149E7
  // FUNCTION: fn_00773
  virtual bool operator()(T* in_cpObject) {
    return true;
  }
  // OFFSET: 0x004148F8
  // FUNCTION: fn_00770
  virtual ~NSchedulerTask() {
  }

  NSchedulerTask(const unsigned int in_Identity, const DWORD in_Time) : m_Identity(in_Identity), m_Time(in_Time) {}
  // INLINED
  DWORD GetTime() const { return m_Time; }
};

template <typename T>
class NScheduler {
public:
  struct TaskCompare {
    // INLINED
    __forceinline bool operator()(const std::shared_ptr<NSchedulerTask<T>>& lhs, const std::shared_ptr<NSchedulerTask<T>>& rhs) const {
      return lhs->GetTime() < rhs->GetTime();
    }
  };

  /* 0004 */ std::multiset<std::shared_ptr<NSchedulerTask<T>>, TaskCompare> m_TaskList;

  // OFFSET: 0x00414745
  // FUNCTION: fn_00766
  NScheduler() {
  }
  // OFFSET: 0x0041489D
  // FUNCTION: fn_00769
  virtual ~NScheduler() {
    m_TaskList.clear();
  }

  // INLINED
  void Init() { this->m_TaskList.clear(); }
  // FOLDED: fn_00687
  void AddTask(const std::shared_ptr<NSchedulerTask<T>>& in_Task) {
    if (in_Task) {
      m_TaskList.insert(in_Task);
    }
  }
  // FOLDED: fn_00689
  bool Process(T* in_cpObject) {
    auto iter = m_TaskList.begin();
    if (iter == m_TaskList.end()) {
      return false;
    }

    bool processed = false;
    std::shared_ptr<NSchedulerTask<T>> task = *iter;
    if (task->GetTime() <= timeGetTime()) {
      m_TaskList.erase(iter);
      if (!(*task)(in_cpObject)) {
        AddTask(task);
      }
      processed = true;
    }
    return processed;
  }
};

class CSessionIdentityKeyGenerator {
public:
  /* 0004 */ unsigned int m_Key;

  // INLINED
  virtual ~CSessionIdentityKeyGenerator() {}

  CSessionIdentityKeyGenerator() : m_Key(0) {}
  // INLINED
  unsigned int Generate() {
    if (this->m_Key >= 0x7FFFFFFF) {
      this->m_Key = 1;
    }
    return ++this->m_Key;
  }
};

struct PACKET_AH_PING {
  /* 0000 */ short PacketType;
};

class CCharacterSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  class lcProcessStep {
  public:
    enum enumStep {
      STEP_NONE = 0,
      STEP_WORK = 1,
      STEP_CLOSE_START = 2,
      STEP_CLOSE_WAIT_IOCP = 3,
      STEP_CLOSE_WAIT_FINAL = 4,
    };

    /* 0004 */ enumStep m_Step;
    /* 0008 */ DWORD m_StartTime;

    // OFFSET: 0x00414883
    // FUNCTION: fn_00768
    lcProcessStep() : m_Step(STEP_NONE), m_StartTime(timeGetTime()) {
    }
    // OFFSET: 0x004149E0
    // FUNCTION: fn_00772
    virtual ~lcProcessStep() {
    }

    // INLINED
    void Set(const enumStep in_Step) {
      this->m_Step = in_Step;
      this->m_StartTime = timeGetTime();
    }
  };

  /* 0028 */ int m_UserCount;
  /* 002C */ lcProcessStep m_ProcessStep;
  /* 0038 */ std::string m_strServerName;
  /* 0050 */ int m_SID;
  /* 0054 */ CCharacterSessionObjectPacketHandler m_PacketHandler;
  /* 0064 */ NStreamObject* m_cpStream;
  /* 0068 */ NScheduler<CCharacterSessionObject> m_Scheduler;
  /* 0074 */ NMessageQueue m_MessageQueue;
  /* 00AC */ NIPAddr m_IPAddr;
  /* 00B4 */ int m_DisconnectReqCnt;
  /* 00B8 */ DWORD m_dwDisconnectTime;
  /* 00BC */ unsigned int m_IdentityKey;
  /* 00C0 */ DWORD m_dwLastSendTime;

  CCharacterSessionObject();
  void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) override;
  virtual ~CCharacterSessionObject();
  virtual void AddDisconnectReqCnt(const char* in_pFileName, const int in_Line);
  virtual int GetDisconnectReqCnt() = 0;
  virtual void Init();

  std::string GetServerName();
  void Init(NStreamObject* in_cpStream, const unsigned long in_IPAddr, const int in_SID, const std::string in_strServerName);
  void ProcessMessage();
  bool Process();
  void fn_00792();
  bool fn_00794(const void* in_pBuf, const unsigned int in_nLen);
  // INLINED
  int GetSID() const { return this->m_SID; }
  // INLINED
  DWORD GetLastRecvTime() { return this->m_PacketHandler.GetLastRecvTime(); }
  // INLINED
  DWORD GetLastSendTime() { return this->m_dwLastSendTime; }
};

static_assert(sizeof(CCharacterSessionObject) == 0xC4, "");

// GLOBAL: gl_00033
static CSessionIdentityKeyGenerator s_sessionIdentityKeyGenerator;

namespace {

// INLINED
inline CAsyncDBLogMgr* GetAsyncDBLogMgr() {
  return CAsyncDBLogMgr::m_cpSelf;
}

class CTask_PeakConcurrentUserDBLog : public NSchedulerTask<CCharacterSessionObject> {
public:
  virtual bool operator()(CCharacterSessionObject* in_cpObject);
  // INLINED
  virtual ~CTask_PeakConcurrentUserDBLog() {}

  CTask_PeakConcurrentUserDBLog() : NSchedulerTask<CCharacterSessionObject>(1, timeGetTime() + 600000) {}
};

class lcCCharacterSessionObjectLivePing : public NSchedulerTask<CCharacterSessionObject> {
public:
  virtual bool operator()(CCharacterSessionObject* in_cpObject);
  // INLINED
  virtual ~lcCCharacterSessionObjectLivePing() {}

  lcCCharacterSessionObjectLivePing() : NSchedulerTask<CCharacterSessionObject>(2, timeGetTime() + 3000) {}
};

// OFFSET: 0x004149EC
// FUNCTION: fn_00774
bool CTask_PeakConcurrentUserDBLog::operator()(CCharacterSessionObject* in_cpObject) {
  GetAsyncDBLogMgr()->AddPeakConcurrentUserDBLog(in_cpObject->GetSID(), in_cpObject->GetServerName(), in_cpObject->m_UserCount);
  this->m_Time += 600000;
  return false;
}

// OFFSET: 0x00414A38
// FUNCTION: fn_00775
bool lcCCharacterSessionObjectLivePing::operator()(CCharacterSessionObject* in_cpObject) {
  DWORD curTime = timeGetTime();
  if (curTime - in_cpObject->GetLastRecvTime() > 18000) {
    in_cpObject->AddDisconnectReqCnt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
        "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharactersessionobject.cpp",
        147);
    return true;
  }

  if (curTime - in_cpObject->GetLastSendTime() > 3000) {
    PACKET_AH_PING packet;
    packet.PacketType = 0x2ADD;
    in_cpObject->fn_00794(&packet, sizeof(packet));
  }

  this->m_Time += 3000;
  return false;
}

}

// OFFSET: 0x00414770
// FUNCTION: fn_00767
CCharacterSessionObject::CCharacterSessionObject()
  : NRecycleObject(std::string("CharacterSessionObject", 22)), m_UserCount(0), m_strServerName("unknwon", 7), m_SID(0), m_DisconnectReqCnt(0),
    m_dwDisconnectTime(0), m_IdentityKey(0), m_dwLastSendTime(timeGetTime()) {
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
}

// OFFSET: 0x004148FF
// FUNCTION: fn_00771
CCharacterSessionObject::~CCharacterSessionObject() {
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x00414C00
// FUNCTION: fn_00785
void CCharacterSessionObject::AddDisconnectReqCnt(const char* in_pFileName, const int in_Line) {
  ++this->m_DisconnectReqCnt;
  CEnterTraceLog::m_cpSelf->WriteFmt(in_pFileName, in_Line, "CCharacterSessionObject::AddDisconnectReqCnt");
}

// OFFSET: 0x00414C26
// FUNCTION: fn_00786
std::string CCharacterSessionObject::GetServerName() {
  return this->m_strServerName;
}

// OFFSET: 0x00414C66
// FUNCTION: fn_00788
void CCharacterSessionObject::Init(NStreamObject* in_cpStream, const unsigned long in_IPAddr, const int in_SID, const std::string in_strServerName) {
  this->m_cpStream = in_cpStream;
  this->m_IPAddr.m_IPAddr = in_IPAddr;
  this->m_SID = in_SID;
  this->m_strServerName = in_strServerName;
  this->m_PacketHandler.ResetField8();
  this->m_PacketHandler.Init(this);
  this->m_Scheduler.Init();
  this->m_MessageQueue.Init();
  this->m_ProcessStep.Set(lcProcessStep::STEP_WORK);
  this->m_DisconnectReqCnt = 0;
  this->m_dwDisconnectTime = 0;
  this->m_UserCount = 0;
  this->m_PacketHandler.fn_00515();
  this->m_IdentityKey = s_sessionIdentityKeyGenerator.Generate();
  CTask_PeakConcurrentUserDBLog* pDBLog = new (std::nothrow) CTask_PeakConcurrentUserDBLog();
  this->m_Scheduler.AddTask(std::shared_ptr<NSchedulerTask<CCharacterSessionObject>>(pDBLog));
  this->m_dwLastSendTime = timeGetTime();
  lcCCharacterSessionObjectLivePing* pLivePing = new (std::nothrow) lcCCharacterSessionObjectLivePing();
  this->m_Scheduler.AddTask(std::shared_ptr<NSchedulerTask<CCharacterSessionObject>>(pLivePing));
}

// OFFSET: 0x00414E14
// FUNCTION: fn_00789
void CCharacterSessionObject::Init() {
  this->m_cpStream = nullptr;
}

// OFFSET: 0x00414E19
// FUNCTION: fn_00790
void CCharacterSessionObject::ProcessMessage() {
  if (WaitForSingleObject(this->m_MessageQueue.GetSemaphoreHandle(), 0) != WAIT_OBJECT_0) {
    return;
  }

  std::tuple<bool, const unsigned int, const unsigned int, const unsigned int> ret = this->m_MessageQueue.Get();
  if (std::get<0>(ret) == true && std::get<1>(ret) == 0x20000) {
    if (this->m_ProcessStep.m_Step == lcProcessStep::STEP_WORK) {
      this->AddDisconnectReqCnt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
          "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharactersessionobject.cpp",
          236);
    }
  }
}

// OFFSET: 0x00414E69
// FUNCTION: fn_00791
bool CCharacterSessionObject::Process() {
  this->ProcessMessage();
  this->m_Scheduler.Process(this);

  if (this->m_ProcessStep.m_Step == lcProcessStep::STEP_WORK) {
    if (this->GetDisconnectReqCnt() == 0) {
      this->m_PacketHandler.Process();
      if (this->m_dwDisconnectTime != 0 && this->m_dwDisconnectTime < timeGetTime()) {
        this->AddDisconnectReqCnt(
            "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
            "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharactersessionobject.cpp",
            73);
      }
    } else {
      this->m_ProcessStep.Set(lcProcessStep::STEP_CLOSE_START);
    }
  } else if (this->m_ProcessStep.m_Step != lcProcessStep::STEP_NONE) {
    this->fn_00792();
  }

  return this->m_ProcessStep.m_Step != lcProcessStep::STEP_NONE;
}

// OFFSET: 0x00414EE2
// FUNCTION: fn_00792
void CCharacterSessionObject::fn_00792() {
  switch (this->m_ProcessStep.m_Step) {
  case lcProcessStep::STEP_CLOSE_START:
    this->m_Scheduler.Init();
    this->m_cpStream->CloseSync(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
        "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharactersessionobject.cpp",
        265);
    this->m_ProcessStep.Set(lcProcessStep::STEP_CLOSE_WAIT_IOCP);
    break;
  case lcProcessStep::STEP_CLOSE_WAIT_IOCP:
    if (this->m_cpStream->m_pendingSend + this->m_cpStream->m_pendingRecv <= 0) {
      this->m_ProcessStep.Set(lcProcessStep::STEP_CLOSE_WAIT_FINAL);
    } else if (this->m_ProcessStep.m_StartTime + 10000 < timeGetTime()) {
      CEnterTraceLog::m_cpSelf->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
          "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharactersessionobject.cpp",
          279,
          "IOCP\xBF\xA1 \xC0\xA7\xC0\xD3\xB5\xC8 \xC0\xDB\xBE\xF7\xC0\xCC \xB8\xB6\xB9\xAB\xB8\xAE \xB5\xC7\xC1\xF6 \xBE\xCA\xBE\xD2\xB4\xD9(%d)",
          this->m_cpStream->m_pendingSend + this->m_cpStream->m_pendingRecv);
      this->m_ProcessStep.Set(lcProcessStep::STEP_CLOSE_WAIT_FINAL);
    }
    break;
  case lcProcessStep::STEP_CLOSE_WAIT_FINAL:
    if (timeGetTime() - this->m_ProcessStep.m_StartTime >= 3000) {
      this->m_PacketHandler.fn_00515();
      this->m_ProcessStep.Set(lcProcessStep::STEP_NONE);
    }
    break;
  }
}

// OFFSET: 0x00414FBE
// FUNCTION: fn_00793
void CCharacterSessionObject::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  this->m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x00414FCA
// FUNCTION: fn_00794
bool CCharacterSessionObject::fn_00794(const void* in_pBuf, const unsigned int in_nLen) {
  if (this->m_ProcessStep.m_Step == lcProcessStep::STEP_WORK) {
    this->m_dwLastSendTime = timeGetTime();
    return this->m_cpStream->Send(static_cast<const char*>(in_pBuf), in_nLen);
  }
  return false;
}
