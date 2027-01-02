#include "CUserServer.h"
#include "CUserServerAcceptThread.h"
#include "CUserServerPacketLengthMgr.h"
#include "CUserSessionObjectPacketHandler.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CAccountConfig.h"
#include "RagnarokLobbyServer/common/CServerInfoList.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObjectPoolInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamObjectMgr.h"

#include <new>
#include <utility>
#include <vector>

class NStreamOperationPacketLength {
public:
  virtual int GetPacketLength(const char* in_pBuffer, const unsigned int in_Bytes) = 0;
  // INLINED
  virtual ~NStreamOperationPacketLength() {
  }
};

class NStreamObject {
public:
  void Init(NPacketHandler* in_handler, NStreamOperationPacketLength* in_packetLength);
  bool Open(const SOCKET in_Socket);
};

namespace {
class NServerStreamOperationPacketLength : public NStreamOperationPacketLength {
public:
  // OFFSET: 0x00415FA8
  // FUNCTION: fn_00844
  virtual int GetPacketLength(const char* in_pBuffer, const unsigned int in_Bytes) {
    if (in_Bytes < 2) {
      return 0;
    }

    unsigned short header = *reinterpret_cast<const unsigned short*>(in_pBuffer);
    auto info = CUserServerPacketLengthMgr::m_cpSelf->GetPacketLength(header);
    unsigned short packetSize = 0;
    if (std::get<0>(info) == 1) {
      packetSize = static_cast<unsigned short>(std::get<1>(info));
    } else if (std::get<0>(info) == 0) {
      if (in_Bytes < 4) {
        return 0;
      }
      packetSize = *reinterpret_cast<const unsigned short*>(in_pBuffer + 2);
      if (packetSize < std::get<1>(info) || packetSize > std::get<2>(info)) {
        return -1;
      }
    } else {
      return -1;
    }

    return (packetSize <= in_Bytes) ? packetSize : 0;
  }

  // OFFSET: 0x0041600C
  // FUNCTION: fn_00845
  virtual ~NServerStreamOperationPacketLength() {
  }
};

// GLOBAL: gl_00112
NServerStreamOperationPacketLength s_userServerStreamOperationPacketLength;
}

class CUserSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  /* 0028 */ char hiddenMembers_0028[0x10];
  /* 0038 */ CUserSessionObjectPacketHandler m_packetHandler;
  /* 0044 */ NStreamObject* m_cpStream;
  /* 0048 */ char hiddenMembers_0048[0x54];
  /* 009C */ DWORD m_ExpireTime;
  /* 00A0 */ unsigned int m_SessionID;

  void Open(NStreamObject* in_pStream, const unsigned long in_IP);
  void OnGoogleOTPResponse(const bool in_bSuccess, const std::string in_ResultMsg);
  void OnLoginResponse(
      const int in_Result,
      const std::string in_ID,
      const CLoginAsyncWork::lCAuthData& in_AuthData,
      const void* in_pUserInfo);
  bool Process();
};

class CUserSessionObjectMgr : public NRecycleObjectPoolInter {
public:
  /* 0004 */ char hiddenMembers_0004[0x3C];
  /* 0040 */ bool m_bOK;

  virtual NRecycleObject* Get();
  virtual void Put(NRecycleObject* in_pObject);
  virtual ~CUserSessionObjectMgr();
  virtual CUserSessionObject* GetSession();

  CUserSessionObjectMgr(const int in_MaxObjCnt);
  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(CUserSessionObjectMgr) == 0x44, "");

// GLOBAL: gl_00111
CUserServer* CUserServer::m_cpSelf = nullptr;

// OFFSET: 0x00416064
// FUNCTION: fn_00846
CUserServer::CUserServer(const std::string in_Name, const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt)
  : CServer(in_Name), m_cpAcceptThread(nullptr), m_cpSessionObjectMgr(nullptr), m_SessionCount(0) {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  if (Create(in_IPAddr, in_Port, in_MaxSessionCnt)) {
    m_bOK = true;
  }
}

// OFFSET: 0x0041613C
// FUNCTION: fn_00847
CUserServer::~CUserServer() {
  Destroy();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

class CUserServerDeletingDestructor : public CUserServer {
public:
  void* ScalarDeletingDestructor(unsigned char flags);
};


// OFFSET: 0x004161F0
// FUNCTION: fn_00849
bool CUserServer::Create(const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt) {
  if (!CUserServerPacketLengthMgr::CreateInstance()) {
    return false;
  }

  m_cpSessionObjectMgr = new (std::nothrow) CUserSessionObjectMgr(in_MaxSessionCnt);
  if (m_cpSessionObjectMgr == nullptr) {
    return false;
  }
  if (!m_cpSessionObjectMgr->isOK()) {
    delete m_cpSessionObjectMgr;
    m_cpSessionObjectMgr = nullptr;
    return false;
  }

  m_cpAcceptThread = new (std::nothrow) CUserServerAcceptThread(GetMyID(), in_IPAddr, in_Port);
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

// OFFSET: 0x004162D3
// FUNCTION: fn_00850
bool CUserServer::CreateInstance() {
  SSERVERINFO info;
  SecureZeroMemory(&info, sizeof(info));
  CServerInfoList::m_cpSelf->GetServerInfo(&info, CAccountConfig::m_cpSelf->m_nSID);
  NIPAddr ip(info.m_dwIP);

  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CUserServer(std::string("UserServer", 10), ip, info.m_nPort, 100);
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

// OFFSET: 0x004163D0
// FUNCTION: fn_00851
void CUserServer::Destroy() {
  if (m_cpAcceptThread != nullptr) {
    delete m_cpAcceptThread;
    m_cpAcceptThread = nullptr;
  }

  if (m_cpSessionObjectMgr != nullptr) {
    delete m_cpSessionObjectMgr;
    m_cpSessionObjectMgr = nullptr;
  }

  CUserServerPacketLengthMgr::DestroyInstance();
}

// OFFSET: 0x004163FC
// FUNCTION: fn_00852
void CUserServer::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00416415
// FUNCTION: fn_00853
CUserSessionObject* CUserServer::FindSession(const unsigned int in_SessionID) {
  auto iter = m_SessionObjectContainer.find(in_SessionID);
  if (iter == m_SessionObjectContainer.end() || iter->second == nullptr) {
    return nullptr;
  }
  return iter->second;
}

// OFFSET: 0x0041644C
// FUNCTION: fn_00854
void CUserServer::OnGoogleOTPResponse(const unsigned int in_SessionID, const bool in_bSuccess, const std::string in_ResultMsg) {
  CUserSessionObject* cpSession = FindSession(in_SessionID);
  if (cpSession != nullptr) {
    cpSession->OnGoogleOTPResponse(in_bSuccess, in_ResultMsg);
  }
}

// OFFSET: 0x004164A8
// FUNCTION: fn_00855
void CUserServer::OnLoginResponse(
    const unsigned int in_SessionID,
    const int in_Result,
    const std::string in_ID,
    const CLoginAsyncWork::lCAuthData& in_AuthData,
    const void* in_pUserInfo) {
  CUserSessionObject* cpSession = FindSession(in_SessionID);
  if (cpSession != nullptr) {
    cpSession->OnLoginResponse(in_Result, in_ID, in_AuthData, in_pUserInfo);
  }
}

// OFFSET: 0x0041650D
// FUNCTION: fn_00856
void CUserServer::ProcessMessage() {
  if (WaitForSingleObject(m_MessageQueue.m_hSemaphore, 0) == WAIT_OBJECT_0) {
    auto ret = m_MessageQueue.Get();
    if (std::get<0>(ret) == true && std::get<1>(ret) == MSG_ACCEPT) {
      OnAccept(static_cast<SOCKET>(std::get<2>(ret)), std::get<3>(ret));
    }
  }
}

// OFFSET: 0x00416550
// FUNCTION: fn_00857
void CUserServer::OnAccept(const SOCKET in_Socket, const unsigned long in_IP) {
  NStreamObject* cpStream = NStreamObjectMgr::m_cpSelf->Alloc(0x5000, 0x19000);
  if (cpStream == nullptr) {
    closesocket(in_Socket);
    return;
  }

  CUserSessionObject* cpSession = m_cpSessionObjectMgr->GetSession();
  if (cpSession == nullptr) {
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(cpStream);
    return;
  }

  cpStream->Init(&cpSession->m_packetHandler, &s_userServerStreamOperationPacketLength);
  cpSession->Open(cpStream, in_IP);
  auto ins = m_SessionObjectContainer.insert(std::pair<const __int64, CUserSessionObject*>(static_cast<__int64>(cpSession->m_SessionID), cpSession));
  if (!ins.second) {
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(cpStream);
    m_cpSessionObjectMgr->Put(cpSession);
    return;
  }

  if (!cpStream->Open(in_Socket)) {
    m_SessionObjectContainer.erase(ins.first);
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(cpStream);
    m_cpSessionObjectMgr->Put(cpSession);
    return;
  }

  cpSession->m_ExpireTime = timeGetTime() + 60000;
}

// OFFSET: 0x0041664A
// FUNCTION: fn_00858
void CUserServer::Process() {
  ProcessMessage();

  m_SessionCount = m_SessionObjectContainer.size();
  std::vector<CUserSessionObject*> deleteList;
  for (auto iter = m_SessionObjectContainer.begin(); iter != m_SessionObjectContainer.end(); ++iter) {
    CUserSessionObject* cpSession = iter->second;
    if (!cpSession->Process()) {
      deleteList.push_back(cpSession);
    }
  }

  for (auto iter = deleteList.begin(); iter != deleteList.end(); ++iter) {
    CUserSessionObject* cpSession = *iter;
    std::map<__int64, CUserSessionObject*>::const_iterator mapIter = m_SessionObjectContainer.find(cpSession->m_SessionID);
    if (mapIter != m_SessionObjectContainer.end()) {
      m_SessionObjectContainer.erase(mapIter);
      NStreamObjectMgr::m_cpSelf->Free(cpSession->m_cpStream);
      m_cpSessionObjectMgr->Put(cpSession);
    }
  }
}

// FOLDED: fn_00628
void CUserServer::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// FOLDED: fn_00629
bool CUserServer::Start() {
  if (!m_cpAcceptThread->Start()) {
    return false;
  }
  return true;
}

// FOLDED: fn_00630
void CUserServer::Stop() {
  m_cpAcceptThread->End();
}
