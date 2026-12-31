#include <winsock2.h>
#include "CUserSessionObjectPacketHandler.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncDBLog/CAsyncDBLogMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/work/CLoginAsyncWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/BSS/CBSSAuthTokenMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CConnectionIPRestriction.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CEnterTraceLog.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CUserList.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CUserVerify.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <windows.h>

class NStreamObject {
public:
  /* 0000 */ char unknown_0000[0x140FC];
  /* 140FC */ int m_pendingRecv;
  /* 14100 */ int m_pendingSend;

  bool Send(const char* in_pBuf, const int in_Len);
  void CloseSync(const char* in_pSourceFileName, int in_SourceLineNum);
};

class NMessageQueue {
public:
  /* 0004 */ CRITICAL_SECTION m_CS;
  /* 001C */ char m_Queue[0x14];
  /* 0030 */ HANDLE m_hSemaphore;
  /* 0034 */ bool m_bOK;

  NMessageQueue();
  virtual ~NMessageQueue();

  void Init();
  void Put(const unsigned int in_Message, const unsigned int in_wParam, const unsigned int in_lParam);
  std::tuple<bool, unsigned int, unsigned int, unsigned int> Get();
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

  // OFFSET: 0x00416C16
  // FUNCTION: fn_00872
  NScheduler() {
  }
  // OFFSET: 0x00416D84
  // FUNCTION: fn_00875
  virtual ~NScheduler() {
    m_Tasks.clear();
  }

  // INLINED
  void Init() {
    m_Tasks.clear();
  }
  // FOLDED: fn_00687
  void AddTask(const std::shared_ptr<NSchedulerTask<T>>& in_Task) {
    if (in_Task) {
      m_Tasks.insert(in_Task);
    }
  }
  // FOLDED: fn_00689
  bool fn_00689(T* in_cpObject) {
    auto iter = m_Tasks.begin();
    if (iter == m_Tasks.end()) {
      return false;
    }

    bool processed = false;
    std::shared_ptr<NSchedulerTask<T>> task = *iter;
    if (task->GetTime() <= timeGetTime()) {
      m_Tasks.erase(iter);
      if (!(*task)(in_cpObject)) {
        AddTask(task);
      }
      processed = true;
    }
    return processed;
  }
};

class CCharacterServer {
public:
  static CCharacterServer* m_cpSelf;

  bool Send(const int in_SID, const void* in_pData, const unsigned int in_Len);
};

struct SUserInfo {
  /* 0000 */ int m_Sex;
  /* 0004 */ char m_PersonalNumber[25];
  /* 001D */ char m_Email[43];
  /* 0048 */ int m_Grade;
};

#pragma pack(push, 1)
struct PACKET_AC_GOOGLE_OTP {
  /* 0000 */ short PacketType;
};

struct PACKET_AC_DUPLICATE_LOGIN {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned char Reason;
};

struct PACKET_HA_DISCONNECT {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int AID;
  /* 0006 */ unsigned char Reason;
};
#pragma pack(pop)

class CSessionIdentityKeyGenerator {
public:
  /* 0004 */ unsigned int m_Key;

  // INLINED
  virtual ~CSessionIdentityKeyGenerator() {
  }

  CSessionIdentityKeyGenerator() : m_Key(0) {
  }
  // INLINED
  unsigned int Generate() {
    if (this->m_Key >= 0x7FFFFFFF) {
      this->m_Key = 1;
    }
    return ++this->m_Key;
  }
};

// GLOBAL: gl_00171
static CSessionIdentityKeyGenerator s_sessionIdentityKeyGenerator;

class CUserSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  class lcProcessStep {
  public:
    /* 0004 */ int m_Step;
    /* 0008 */ DWORD m_StepTime;

    // OFFSET: 0x00416D6A
    // FUNCTION: fn_00874
    lcProcessStep() : m_Step(0), m_StepTime(timeGetTime()) {
    }
    // OFFSET: 0x00416EE1
    // FUNCTION: fn_00877
    virtual ~lcProcessStep() {
    }
  };

  /* 0028 */ int m_State;
  /* 002C */ lcProcessStep m_ProcessStep;
  /* 0038 */ CUserSessionObjectPacketHandler m_unknown_0038;
  /* 0044 */ NStreamObject* m_cpStream;
  /* 0048 */ NScheduler<CUserSessionObject> m_unknown_0048;
  /* 0054 */ NMessageQueue m_MessageQueue;
  /* 008C */ NIPAddr m_IPAddr;
  /* 0094 */ int m_DisconnectReqCnt;
  /* 0098 */ DWORD m_DisconnectTime;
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

  CUserSessionObject();
  // FOLDED: fn_00692
  void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) override {
    m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
  }
  virtual ~CUserSessionObject();
  virtual void Close(const char* in_pSourceFileName, const int in_SourceLineNum, const unsigned int in_Delay);
  virtual int IsConnected() = 0;

  void Init() override;
  void ProcessMessage();
  bool Process();
  void fn_00888(NStreamObject* in_cpStream, const unsigned long in_IPAddr);
  void fn_00893();
  void OnGoogleOTPResponse(const bool in_bSuccess, const std::string in_ResultMsg);
  void OnLoginResponse(const int in_Result, const std::string in_ID, const CLoginAsyncWork::lCAuthData& in_AuthData, const void* in_pUserInfo);
  void fn_00898();
  NIPAddr GetIPAddr();
  bool Send(const char* in_pBuf, const int in_Len);
  void SetEmail(const std::string in_Email);
  void SetID(const std::string in_ID);
  void SetPersonalNumber(const std::string in_PersonalNumber);
  unsigned int GetAID();
  std::string GetEmail();
  std::string GetID();
};

static_assert(sizeof(CUserSessionObject) == 0x100, "");

// OFFSET: 0x00416C41
// FUNCTION: fn_00873
CUserSessionObject::CUserSessionObject()
  : NRecycleObject(std::string("UserSessionObject", 17)), m_DisconnectReqCnt(0), m_DisconnectTime(0), m_ExpireTime(0), m_SessionID(0) {
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
}

// OFFSET: 0x00416DDF
// FUNCTION: fn_00876
CUserSessionObject::~CUserSessionObject() {
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x00416F62
// FUNCTION: fn_00883
void CUserSessionObject::Close(const char* in_pSourceFileName, const int in_SourceLineNum, const unsigned int in_Delay) {
  ++m_DisconnectReqCnt;
  m_DisconnectTime = timeGetTime() + in_Delay;
}

// OFFSET: 0x00417001
// FUNCTION: fn_00887
void CUserSessionObject::OnGoogleOTPResponse(const bool in_bSuccess, const std::string in_ResultMsg) {
  CEnterTraceLog::m_cpSelf->WriteTraceFmt(
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
      "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp",
      383, m_SessionID, m_AID, "google otp auth result:%d msg:%s", in_bSuccess, in_ResultMsg.c_str());
  if (m_State != 3) {
    CUserSessionObjectPacketHandler::SendPacket_AC_REFUSE_LOGIN(this, 0x77, nullptr, "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 388, 5000);
  } else if (!in_bSuccess) {
    CUserSessionObjectPacketHandler::SendPacket_AC_REFUSE_LOGIN(this, 0x14, nullptr, "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 394, 5000);
  } else {
    m_State = 4;
    fn_00898();
  }
}

// OFFSET: 0x00417141
// FUNCTION: fn_00890
void CUserSessionObject::OnLoginResponse(const int in_Result, const std::string in_ID, const CLoginAsyncWork::lCAuthData& in_AuthData,
                                         const void* in_pUserInfo) {
  if (m_State != 1) {
    CUserSessionObjectPacketHandler::SendPacket_AC_REFUSE_LOGIN(this, 0x77, nullptr, "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 283, 5000);
    return;
  }
  if (in_Result != 1) {
    CUserSessionObjectPacketHandler::SendPacket_AC_REFUSE_LOGIN(this, 0x77, nullptr, "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 290, 5000);
    CEnterTraceLog::m_cpSelf->WriteTraceFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 291, m_SessionID, m_AID, "fail: login async work");
    return;
  }
  if (in_AuthData.m_Result != 3 && in_AuthData.m_Result != 0x6A) {
    CUserSessionObjectPacketHandler::SendPacket_AC_REFUSE_LOGIN(
        this, static_cast<unsigned char>(in_AuthData.m_Result), in_AuthData.m_BlockDate.c_str(), "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 298, 5000);
    CEnterTraceLog::m_cpSelf->WriteTraceFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 299, m_SessionID, m_AID, "fail: id/pwd mismatch.");
    return;
  }
  const SUserInfo* pUserInfo = static_cast<const SUserInfo*>(in_pUserInfo);
  m_AID = in_AuthData.m_AID;
  SetID(in_ID);
  m_Sex = pUserInfo->m_Sex;
  SetEmail(pUserInfo->m_Email);
  SetPersonalNumber(pUserInfo->m_PersonalNumber);
  m_Grade = pUserInfo->m_Grade;
  if (!CConnectionIPRestriction::m_cpSelf->IsPermitted(GetID(), GetIPAddr())) {
    CUserSessionObjectPacketHandler::SendPacket_AC_REFUSE_LOGIN(this, 0x77, nullptr, "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 315, 5000);
    CEnterTraceLog::m_cpSelf->WriteTraceFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 316, m_SessionID, m_AID, "fail: connection ip restriction user");
    return;
  }
  std::pair<bool, SUserData> ret = CUserList::m_cpSelf->fn_00352(m_AID);
  if (ret.first == true) {
    if (ret.second.m_nSID > 0) {
      PACKET_HA_DISCONNECT packet;
      packet.PacketType = 0x290D;
      packet.AID = m_AID;
      packet.Reason = 2;
      CCharacterServer::m_cpSelf->Send(ret.second.m_nSID, &packet, 7);
    } else {
      CUserList::m_cpSelf->fn_00349(m_AID);
    }
    PACKET_AC_DUPLICATE_LOGIN packet;
    packet.PacketType = 0x81;
    packet.Reason = 2;
    if (m_ProcessStep.m_Step == 1) {
      m_cpStream->Send(reinterpret_cast<const char*>(&packet), 3);
    }
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 348, 5000);
    CEnterTraceLog::m_cpSelf->WriteTraceFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 350, m_SessionID, m_AID, "fail: duplicate login attempt.");
    return;
  }
  if (in_AuthData.m_GOTPFlag != 0) {
    m_State = 2;
    PACKET_AC_GOOGLE_OTP packet;
    packet.PacketType = 0xA73;
    if (m_ProcessStep.m_Step == 1) {
      m_cpStream->Send(reinterpret_cast<const char*>(&packet), 2);
    }
    m_ExpireTime = timeGetTime() + 300000;
    CEnterTraceLog::m_cpSelf->WriteTraceFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
                "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp", 369, m_SessionID, m_AID, "google otp user found and request client");
    return;
  }
  m_State = 4;
  fn_00898();
}

// OFFSET: 0x00417135
// FUNCTION: fn_00889
void CUserSessionObject::Init() {
  this->m_cpStream = nullptr;
  this->m_AID = 0;
}

// OFFSET: 0x004170AE
// FUNCTION: fn_00888
void CUserSessionObject::fn_00888(NStreamObject* in_cpStream, const unsigned long in_IPAddr) {
  this->m_cpStream = in_cpStream;
  this->m_IPAddr.m_IPAddr = in_IPAddr;
  this->m_unknown_0038.ResetField8();
  this->m_unknown_0038.SetSessionObject(this);
  this->m_unknown_0048.Init();
  this->m_MessageQueue.Init();
  this->m_ProcessStep.m_Step = 1;
  this->m_ProcessStep.m_StepTime = timeGetTime();
  this->m_DisconnectReqCnt = 0;
  this->m_ExpireTime = 0;
  this->m_AID = 0;
  this->m_unknown_0038.fn_00515();
  unsigned int sessionID = s_sessionIdentityKeyGenerator.Generate();
  this->m_State = 0;
  this->m_SessionID = sessionID;
}

// OFFSET: 0x0041753E
// FUNCTION: fn_00893
void CUserSessionObject::fn_00893() {
  switch (this->m_ProcessStep.m_Step) {
  case 2:
    if (timeGetTime() < this->m_DisconnectTime) {
      return;
    }
    this->m_cpStream->CloseSync(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp",
        0x1AA);
    this->m_ProcessStep.m_Step = 3;
    this->m_ProcessStep.m_StepTime = timeGetTime();
    break;
  case 3:
    if (this->m_cpStream->m_pendingSend + this->m_cpStream->m_pendingRecv <= 0) {
      this->m_ProcessStep.m_Step = 4;
      this->m_ProcessStep.m_StepTime = timeGetTime();
    } else if (this->m_ProcessStep.m_StepTime + 10000 < timeGetTime()) {
      CEnterTraceLog::m_cpSelf->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
          "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp",
          0x1B9,
          "IOCP\xBF\xA1 \xC0\xA7\xC0\xD3\xB5\xC8 \xC0\xDB\xBE\xF7\xC0\xCC \xB8\xB6\xB9\xAB\xB8\xAE \xB5\xC7\xC1\xF6 \xBE\xCA\xBE\xD2\xB4\xD9(%d)",
          this->m_cpStream->m_pendingSend + this->m_cpStream->m_pendingRecv);
      this->m_ProcessStep.m_Step = 4;
      this->m_ProcessStep.m_StepTime = timeGetTime();
    }
    break;
  case 4:
    if (timeGetTime() - this->m_ProcessStep.m_StepTime >= 3000) {
      this->m_unknown_0038.fn_00515();
      this->m_ProcessStep.m_Step = 0;
      this->m_ProcessStep.m_StepTime = timeGetTime();
    }
    break;
  }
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

// OFFSET: 0x004176D3
// FUNCTION: fn_00898
void CUserSessionObject::fn_00898() {
  unsigned int authCode = rand();
  SUserData data;
  memset(&data, 0, sizeof(data));
  data.m_nAuthCode = authCode;
  data.m_nAID = m_AID;
  data.m_nSex = 1;
  data.m_nTotalUsingTime = m_Sex;
  data.m_dwIP = GetIPAddr();
  data.m_nSID = -1;
  data.m_bIsConnected = 0;
  _snprintf_s(data.m_szID, sizeof(data.m_szID), _TRUNCATE, "%s", GetID().c_str());
  _snprintf_s(data.m_szEmail, sizeof(data.m_szEmail), _TRUNCATE, "%s", GetEmail().c_str());
  _snprintf_s(data.m_szPersonalNum, sizeof(data.m_szPersonalNum), _TRUNCATE, "%s", m_PersonalNumber.c_str());
  m_AuthCode = m_Grade;
  _snprintf_s(data.unknown_0084, 17, _TRUNCATE, CBSSAuthTokenMgr::m_cpSelf->GetAuthToken().c_str());
  CBSSAuthTokenMgr::m_cpSelf->fn_00582(data.m_nAID, data.unknown_0084);
  CUserList::m_cpSelf->Insert(data.m_nAID, data);
  CUserSessionObjectPacketHandler::SendPacket_AC_ACCEPT_LOGIN3(this, data);
  CUserVerify::m_cpSelf->UpdateUserVerify(m_AID, 1200000);
  CAsyncDBLogMgr::m_cpSelf->AddConnectDBLog(1, m_AID, GetID(), GetIPAddr());
  Close(
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
      "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp",
      218, 6000);
  CEnterTraceLog::m_cpSelf->WriteTraceFmt(
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
      "accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobject.cpp",
      220, m_SessionID, m_AID, "success login");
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
