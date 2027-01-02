#include "CAdminSessionObject.h"
#include "CAdminServerFileLog.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CEnterTraceLog.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Server/CharacterServer/CCharacterServer.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamObject.h"

#include <string>
#include <tuple>

class CAdminSessionIdentityKeyGenerator {
public:
  /* 0004 */ unsigned int m_LastKey;

  // INLINED
  CAdminSessionIdentityKeyGenerator() : m_LastKey(0) {
  }
  // INLINED
  virtual ~CAdminSessionIdentityKeyGenerator() {
  }

  // INLINED
  unsigned int Generate() {
    if (m_LastKey >= 0x7FFFFFFF) {
      m_LastKey = 1;
    }
    return ++m_LastKey;
  }
};

// GLOBAL: gl_00221
static CAdminSessionIdentityKeyGenerator g_AdminSessionIdentityKeyGenerator;

// OFFSET: 0x004126EA
// FUNCTION: fn_00670
CAdminSessionObject::CAdminSessionObject()
  : NRecycleObject(std::string("CharacterSessionObject", 22)), m_DisconnectReqCnt(0), m_DisconnectTime(0), m_IdentityKey(0), m_LastSendTime(timeGetTime()) {
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
}

// OFFSET: 0x004128EA
// FUNCTION: fn_00675
CAdminSessionObject::~CAdminSessionObject() {
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x00412A69
// FUNCTION: fn_00683
void CAdminSessionObject::AddDisconnectReqCnt(const char* in_pSourceFileName, const int in_SourceLineNum) {
  ++m_DisconnectReqCnt;
  CEnterTraceLog::m_cpSelf->WriteFmt(in_pSourceFileName, in_SourceLineNum, "CAdminSessionObject::AddDisconnectReqCnt");
}

// OFFSET: 0x00412A96
// FUNCTION: fn_00685
void CAdminSessionObject::Open(NStreamObject* in_cpStreamObject, const unsigned long in_IP) {
  m_cpStreamObject = in_cpStreamObject;
  m_IPAddr.m_IPAddr = in_IP;
  m_PacketHandler.Clear();
  m_PacketHandler.SetSessionObject(this);
  m_Scheduler.Clear();
  m_MessageQueue.Init();
  m_ProcessStep.SetStep(1);
  m_DisconnectReqCnt = 0;
  m_DisconnectTime = 0;
  m_PacketHandler.fn_00515();
  m_IdentityKey = g_AdminSessionIdentityKeyGenerator.Generate();
  m_LastSendTime = timeGetTime();
}

// OFFSET: 0x00412B20
// FUNCTION: fn_00686
void CAdminSessionObject::Init() {
  m_cpStreamObject = nullptr;
}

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
    m_Scheduler.Clear();
    m_cpStreamObject->CloseSync(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp", 0xB6);
    m_ProcessStep.SetStep(3);
    break;
  case 3:
    if (m_cpStreamObject->m_pendingSend + m_cpStreamObject->m_pendingRecv <= 0) {
      m_ProcessStep.SetStep(4);
    } else if (m_ProcessStep.m_StepTime + 10000 < timeGetTime()) {
      CEnterTraceLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobject.cpp", 0xC4,
        "IOCP\xBF\xA1 \xC0\xA7\xC0\xD3\xB5\xC8 \xC0\xDB\xBE\xF7\xC0\xCC \xB8\xB6\xB9\xAB\xB8\xAE \xB5\xC7\xC1\xF6 \xBE\xCA\xBE\xD2\xB4\xD9(%d)",
        m_cpStreamObject->m_pendingSend + m_cpStreamObject->m_pendingRecv);
      m_ProcessStep.SetStep(4);
    }
    break;
  case 4:
    if (timeGetTime() - m_ProcessStep.m_StepTime >= 3000) {
      m_PacketHandler.fn_00515();
      m_ProcessStep.SetStep(0);
    }
    break;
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

// OFFSET: 0x00412C25
// FUNCTION: fn_00690
bool CAdminSessionObject::Process() {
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
      m_ProcessStep.SetStep(2);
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
