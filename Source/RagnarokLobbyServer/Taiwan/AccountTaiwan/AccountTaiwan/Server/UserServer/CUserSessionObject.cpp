#include <string>
#include <tuple>
#include <windows.h>

class NInter {
public:
  virtual void PostInterMessage(unsigned int in_Msg, unsigned int in_wParam, unsigned int in_lParam) = 0;
  virtual ~NInter();
};

class NRecycleObject {
public:
  /* 0004 */ std::string m_Name;

  virtual void Init() = 0;
  virtual ~NRecycleObject();
};

class NObject {
public:
  /* 0004 */ unsigned int m_MyID;

  virtual ~NObject();
};

class NStreamObject {
public:
  bool Send(const char* in_pBuf, const int in_Len);
};

class NMessageQueue {
public:
  /* 0004 */ CRITICAL_SECTION m_CS;
  /* 001C */ char m_Queue[0x14];
  /* 0030 */ HANDLE m_hSemaphore;
  /* 0034 */ bool m_bOK;

  virtual ~NMessageQueue();

  std::tuple<bool, unsigned int, unsigned int, unsigned int> Get();
};

class CUserSessionObject;

class lcUnknown0038 {
public:
  /* 0004 */ char unknown_0004[0x8];

  virtual ~lcUnknown0038();
  // INLINED
  virtual void Process() {
  }
};

class lcUnknown0048 {
public:
  /* 0000 */ char unknown_0000[0xC];

  void fn_00689(CUserSessionObject* in_pSession);
};

class CUserSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  class lcProcessStep {
  public:
    /* 0004 */ int m_Step;
    /* 0008 */ DWORD m_StepTime;

    virtual ~lcProcessStep();
  };

  /* 0028 */ int m_State;
  /* 002C */ lcProcessStep m_ProcessStep;
  /* 0038 */ lcUnknown0038 m_unknown_0038;
  /* 0044 */ NStreamObject* m_cpStream;
  /* 0048 */ lcUnknown0048 m_unknown_0048;
  /* 0054 */ NMessageQueue m_MessageQueue;
  /* 008C */ char unknown_008C[0x10];
  /* 009C */ DWORD m_ExpireTime;
  /* 00A0 */ unsigned int m_SessionID;
  /* 00A4 */ unsigned int m_AID;
  /* 00A8 */ unsigned int m_AuthCode;
  /* 00AC */ unsigned int m_ClientType;
  /* 00B0 */ std::string m_ID;
  /* 00C8 */ int m_Sex;
  /* 00CC */ std::string m_Email;
  /* 00E4 */ std::string m_PersonalNumber;
  /* 00FC */ unsigned int m_Grade;

  virtual ~CUserSessionObject();
  virtual void Close(const char* in_pSourceFileName, const int in_SourceLineNum, const unsigned int in_Delay) = 0;
  virtual int IsConnected() = 0;

  void Init() override;
  void ProcessMessage();
  bool Process();
  void fn_00893();
  bool Send(const char* in_pBuf, const int in_Len);
  void SetEmail(const std::string in_Email);
  void SetID(const std::string in_ID);
  void SetPersonalNumber(const std::string in_PersonalNumber);
  unsigned int GetAID();
  std::string GetEmail();
  std::string GetID();
};

// OFFSET: 0x00417135
// FUNCTION: fn_00889
void CUserSessionObject::Init() {
  this->m_cpStream = nullptr;
  this->m_AID = 0;
}

// OFFSET: 0x00417471
// FUNCTION: fn_00891
void CUserSessionObject::ProcessMessage() {
  if (WaitForSingleObject(this->m_MessageQueue.m_hSemaphore, 0) == WAIT_OBJECT_0) {
    std::tuple<bool, unsigned int, unsigned int, unsigned int> ret = this->m_MessageQueue.Get();
    if (std::get<0>(ret) == true && std::get<1>(ret) == 0x20000 && this->m_ProcessStep.m_Step == 1) {
      this->Close(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
          "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp",
          161, 0);
    }
  }
}

// OFFSET: 0x004174C3
// FUNCTION: fn_00892
bool CUserSessionObject::Process() {
  ProcessMessage();
  m_unknown_0048.fn_00689(this);
  if (m_ProcessStep.m_Step == 1) {
    if (!IsConnected()) {
      m_unknown_0038.Process();
      if (m_ExpireTime != 0 && m_ExpireTime < timeGetTime()) {
        Close(
            "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
            "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp",
            77, 0);
      }
    } else {
      m_ProcessStep.m_Step = 2;
      m_ProcessStep.m_StepTime = timeGetTime();
    }
  } else if (m_ProcessStep.m_Step != 0) {
    fn_00893();
  }
  return m_ProcessStep.m_Step != 0;
}

// OFFSET: 0x00417622
// FUNCTION: fn_00894
bool CUserSessionObject::Send(const char* in_pBuf, const int in_Len) {
  if (this->m_ProcessStep.m_Step == 1) {
    return this->m_cpStream->Send(in_pBuf, in_Len);
  }
  return false;
}

// OFFSET: 0x00416F82
// FUNCTION: fn_00884
unsigned int CUserSessionObject::GetAID() {
  return this->m_AID;
}
// OFFSET: 0x0041763A
// FUNCTION: fn_00895
void CUserSessionObject::SetEmail(const std::string in_Email) {
  this->m_Email = in_Email;
}

// OFFSET: 0x00416F89
// FUNCTION: fn_00885
std::string CUserSessionObject::GetEmail() {
  return this->m_Email;
}
// OFFSET: 0x0041766D
// FUNCTION: fn_00896
void CUserSessionObject::SetID(const std::string in_ID) {
  this->m_ID = in_ID;
}

// OFFSET: 0x00416FC5
// FUNCTION: fn_00886
std::string CUserSessionObject::GetID() {
  return this->m_ID;
}
// OFFSET: 0x004176A0
// FUNCTION: fn_00897
void CUserSessionObject::SetPersonalNumber(const std::string in_PersonalNumber) {
  this->m_PersonalNumber = in_PersonalNumber;
}
