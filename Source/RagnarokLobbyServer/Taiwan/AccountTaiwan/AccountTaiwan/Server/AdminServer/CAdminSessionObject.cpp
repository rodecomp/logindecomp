#include <memory>
#include <set>
#include <tuple>
#include <windows.h>

class NStreamObject {
public:
  bool Send(const char* in_pBuffer, const int in_Bytes);
};

class NMessageQueue {
public:
  /* 0000 */ char unknown_0000[0x30];
  /* 0030 */ HANDLE m_hSemaphore;
  /* 0034 */ char unknown_0034[0x4];

  void Put(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  std::tuple<bool, unsigned int, unsigned int, unsigned int> Get();
};

template <typename T>
class NSchedulerTask {
public:
  /* 0004 */ unsigned int m_Identity;
  /* 0008 */ unsigned long m_Time;

  virtual bool operator()(T* in_cpObject) = 0;
};

template <typename T>
class NScheduler {
public:
  struct lcTaskCompare {
    // INLINED
    __forceinline bool operator()(const std::shared_ptr<NSchedulerTask<T>>& in_lhs, const std::shared_ptr<NSchedulerTask<T>>& in_rhs) const {
      return in_lhs->m_Time < in_rhs->m_Time;
    }
  };

  /* 0004 */ std::multiset<std::shared_ptr<NSchedulerTask<T>>, lcTaskCompare> m_Tasks;

  virtual ~NScheduler();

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
  /* 0034 */ char unknown_0034[0x10];
  /* 0044 */ NStreamObject* m_cpStreamObject;
  /* 0048 */ NScheduler<CAdminSessionObject> m_Scheduler;
  /* 0054 */ NMessageQueue m_MessageQueue;
  /* 008C */ char unknown_008C[0xC];
  /* 0098 */ unsigned long m_DisconnectTime;
  /* 009C */ unsigned int m_IdentityKey;
  /* 00A0 */ unsigned long m_LastSendTime;

  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual ~CAdminSessionObject();
  virtual void AddDisconnectReqCnt(const char* in_pSourceFileName, const int in_SourceLineNum) = 0;
  virtual int GetDisconnectReqCnt() = 0;

  void MessageProcess();
  bool Send(const char* in_pBuffer, const int in_Bytes);
};

// OFFSET: 0x00412B48
// FUNCTION: fn_00688
void CAdminSessionObject::MessageProcess() {
  if (WaitForSingleObject(this->m_MessageQueue.m_hSemaphore, 0) == WAIT_OBJECT_0) {
    std::tuple<bool, unsigned int, unsigned int, unsigned int> ret = this->m_MessageQueue.Get();
    if (std::get<0>(ret) == true && std::get<1>(ret) == 0x20000 && this->m_ProcessStep.m_Step == 1) {
      this->AddDisconnectReqCnt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp",
        0x99);
    }
  }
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
