#include "CAdminServerAcceptThread.h"
#include "CAdminServer.h"
#include "CAdminServerConfig.h"
#include "CAdminServerFileLog.h"
#include "RagnarokLobbyServer/common/NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObjectPoolInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NPacketHandler.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamObjectMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamOperationPacketLength.h"

#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

namespace {

class CAdminServerStreamOperationPacketLength : public NStreamOperationPacketLength {
public:
  // OFFSET: 0x00410DAF
  // FUNCTION: fn_00599
  virtual int GetPacketLength(const char* in_pBuf, const unsigned int in_Bytes) {
    if (in_Bytes < 8) {
      return 0;
    }

    char Header[5] = {};
    memcpy_s(Header, sizeof(Header), in_pBuf, 4);
    char Length[5] = {};
    memcpy_s(Length, sizeof(Length), in_pBuf + 4, 4);

    atol(Header);
    unsigned int nLength = atol(Length);
    if (nLength < 8 || nLength > 256) {
      return -1;
    }

    return (nLength <= in_Bytes) ? nLength : 0;
  }

  // INLINED
  virtual ~CAdminServerStreamOperationPacketLength() {
  }
};

// GLOBAL: gl_00114
CAdminServerStreamOperationPacketLength g_AdminServerStreamOperationPacketLength;

}

class CAdminSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CAdminSessionObject* m_cpSession;
  /* 000C */ DWORD m_LastPacketTime;

  unsigned int GetObjectID() override;
  int Process() override;
};

class CAdminSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  /* 0028 */ char unknown_0028[0xC];
  /* 0034 */ CAdminSessionObjectPacketHandler m_PacketHandler;
  /* 0044 */ NStreamObject* m_cpStreamObject;
  /* 0048 */ char unknown_0048[0x44];
  /* 008C */ NIPAddr m_IPAddr;
  /* 0094 */ char unknown_0094[0x8];
  /* 009C */ unsigned int m_IdentityKey;
  /* 00A0 */ unsigned long m_LastSendTime;

  // FOLDED: fn_00621
  NIPAddr GetIPAddr() {
    return m_IPAddr;
  }
  void fn_00685(NStreamObject* in_cpStreamObject, unsigned long in_IP);
  bool fn_00690();
};

static_assert(sizeof(CAdminSessionObject) == 0xA4, "");

class CAdminSessionObjectMgr : public NRecycleObjectPoolInter {
public:
  /* 0004 */ char unknown_0004[0x3C];
  /* 0040 */ bool m_bOK;

  CAdminSessionObjectMgr(const int in_MaxObjCnt);
  virtual NRecycleObject* Get();
  virtual void Put(NRecycleObject* in_pObject);
  virtual ~CAdminSessionObjectMgr();
  virtual CAdminSessionObject* GetSession();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(CAdminSessionObjectMgr) == 0x44, "");

// GLOBAL: gl_00113
CAdminServer* CAdminServer::m_cpSelf = nullptr;

// OFFSET: 0x0041124F
// FUNCTION: fn_00610
CAdminServer::CAdminServer(const std::string in_Name, const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt)
  : CServer(in_Name), m_cpAcceptThread(nullptr), m_cpSessionPool(nullptr), m_SessionCount(0) {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  if (Create(in_IPAddr, in_Port, in_MaxSessionCnt)) {
    m_bOK = true;
  }
}

// OFFSET: 0x0041142A
// FUNCTION: fn_00615
CAdminServer::~CAdminServer() {
  Destroy();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x00411508
// FUNCTION: fn_00618
bool CAdminServer::Create(const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt) {
  if (!CAdminServerFileLog::CreateInstance()) {
    return false;
  }

  m_cpSessionPool = new (std::nothrow) CAdminSessionObjectMgr(in_MaxSessionCnt);
  if (m_cpSessionPool == nullptr) {
    return false;
  }
  if (!m_cpSessionPool->isOK()) {
    delete m_cpSessionPool;
    m_cpSessionPool = nullptr;
    return false;
  }

  m_cpAcceptThread = new (std::nothrow) CAdminServerAcceptThread(GetMyID(), in_IPAddr, in_Port);
  if (m_cpAcceptThread == nullptr) {
    return false;
  }
  if (!m_cpAcceptThread->isOK()) {
    delete m_cpAcceptThread;
    m_cpAcceptThread = nullptr;
    return false;
  }

  return true;
}

// OFFSET: 0x004115EB
// FUNCTION: fn_00619
bool CAdminServer::CreateInstance() {
  NIPAddr ip = CAdminServerConfig::m_cpSelf->GetIPAddr();
  const int port = CAdminServerConfig::m_cpSelf->m_port;
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAdminServer(std::string("AdminServer", 11), ip, port, 2);
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  return true;
}

// OFFSET: 0x004116C3
// FUNCTION: fn_00620
void CAdminServer::Destroy() {
  if (m_cpAcceptThread != nullptr) {
    delete m_cpAcceptThread;
    m_cpAcceptThread = nullptr;
  }

  if (m_cpSessionPool != nullptr) {
    delete m_cpSessionPool;
    m_cpSessionPool = nullptr;
  }

  CAdminServerFileLog::DestroyInstance();
}

// OFFSET: 0x0041178F
// FUNCTION: fn_00624
CAdminSessionObject* CAdminServer::GetSessionObject(const unsigned int in_IdentityKey) {
  auto iter = m_SessionContainer.find(in_IdentityKey);
  if (iter == m_SessionContainer.end()) {
    return nullptr;
  }

  return iter->second;
}

// OFFSET: 0x004117C4
// FUNCTION: fn_00625
void CAdminServer::ProcessMessage() {
  if (WaitForSingleObject(m_MessageQueue.GetSemaphoreHandle(), 0) == WAIT_OBJECT_0) {
    auto ret = m_MessageQueue.Get();
    if (std::get<0>(ret) == true && std::get<1>(ret) == CAdminServerAcceptThread::MSG_ACCEPT) {
      OnAccept(static_cast<SOCKET>(std::get<2>(ret)), std::get<3>(ret));
    }
  }
}

// OFFSET: 0x00411807
// FUNCTION: fn_00626
void CAdminServer::OnAccept(const SOCKET in_Socket, const unsigned long in_IP) {
  NStreamObject* stream = NStreamObjectMgr::m_cpSelf->Alloc(0x5000, 0x19000);
  if (stream == nullptr) {
    closesocket(in_Socket);
    return;
  }

  CAdminSessionObject* session = m_cpSessionPool->GetSession();
  if (session == nullptr) {
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(stream);
    return;
  }

  stream->Init(&session->m_PacketHandler, &g_AdminServerStreamOperationPacketLength);
  session->fn_00685(stream, in_IP);
  auto result = m_SessionContainer.insert(decltype(m_SessionContainer)::value_type(session->m_IdentityKey, session));
  if (!result.second) {
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(stream);
    m_cpSessionPool->Put(session);
    return;
  }

  if (!stream->fn_01338(in_Socket)) {
    m_SessionContainer.erase(result.first);
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(stream);
    m_cpSessionPool->Put(session);
    return;
  }

  NOutputTextMgr::InsertFmt(NOutputTextMgr::m_cpSelf, "[%s] accept session object( %s )", session->GetName().c_str(), fn_01133(session->GetIPAddr()));
}

// OFFSET: 0x00411952
// FUNCTION: fn_00627
void CAdminServer::Process() {
  ProcessMessage();

  m_SessionCount = m_SessionContainer.size();
  std::vector<CAdminSessionObject*> deleteList;
  for (auto iter = m_SessionContainer.begin(); iter != m_SessionContainer.end(); ++iter) {
    CAdminSessionObject* session = iter->second;
    if (!session->fn_00690()) {
      deleteList.push_back(session);
    }
  }

  for (auto entry = deleteList.begin(); entry != deleteList.end(); ++entry) {
    CAdminSessionObject* session = *entry;
    std::map<__int64, CAdminSessionObject*>::const_iterator iter = m_SessionContainer.find(session->m_IdentityKey);
    if (iter != m_SessionContainer.end()) {
      NOutputTextMgr::InsertFmt(NOutputTextMgr::m_cpSelf, "[%s] disconnect session object( %s )", session->GetName().c_str(), fn_01133(session->GetIPAddr()));
      m_SessionContainer.erase(iter);
      NStreamObjectMgr::m_cpSelf->Free(session->m_cpStreamObject);
      m_cpSessionPool->Put(session);
    }
  }
}

// OFFSET: 0x00411AAC
// FUNCTION: fn_00628
void CAdminServer::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x00411AB8
// FUNCTION: fn_00629
bool CAdminServer::Start() {
  if (!m_cpAcceptThread->Start()) {
    return false;
  }
  return true;
}

// OFFSET: 0x00411AC6
// FUNCTION: fn_00630
void CAdminServer::Stop() {
  m_cpAcceptThread->End();
}
