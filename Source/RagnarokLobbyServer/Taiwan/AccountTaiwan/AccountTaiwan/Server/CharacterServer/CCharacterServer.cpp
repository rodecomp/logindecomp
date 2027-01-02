#include "CCharacterServer.h"
#include "CCharacterServerAcceptThread.h"
#include "CCharacterServerPacketLengthMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CAccountConfig.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CEnterTraceLog.h"
#include "RagnarokLobbyServer/common/CServerInfoList.h"
#include "RagnarokLobbyServer/common/NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObjectPoolInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NPacketHandler.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamObjectMgr.h"

#include <new>
#include <vector>

class NStreamOperationPacketLength {
public:
  virtual int GetPacketLength(const char* in_pBuffer, const unsigned int in_Bytes) = 0;
  // INLINED
  virtual ~NStreamOperationPacketLength() {
  }
};

namespace {
class NServerStreamOperationPacketLength : public NStreamOperationPacketLength {
public:
  // OFFSET: 0x0041365C
  // FUNCTION: fn_00725
  virtual int GetPacketLength(const char* in_pBuffer, const unsigned int in_Bytes) {
    if (in_Bytes < 2) {
      return 0;
    }

    unsigned short header = *reinterpret_cast<const unsigned short*>(in_pBuffer);
    auto info = CCharacterServerPacketLengthMgr::m_cpSelf->GetPacketLength(header);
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
};

// GLOBAL: gl_00108
NServerStreamOperationPacketLength s_characterServerStreamOperationPacketLength;
}

class CCharacterSessionObjectMgr : public NRecycleObjectPoolInter {
public:
  /* 0004 */ char hiddenMembers_0004[0x3C];
  /* 0040 */ bool m_bOK;

  CCharacterSessionObjectMgr(const int in_MaxObjCnt);
  virtual NRecycleObject* Get();
  virtual void Put(NRecycleObject* in_pObject);
  virtual ~CCharacterSessionObjectMgr();
  virtual CCharacterSessionObject* GetSession();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(CCharacterSessionObjectMgr) == 0x44, "");

class CCharacterSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CCharacterSessionObject* m_cpCharacterSessionObject;
  /* 000C */ unsigned long m_LastPacketTime;

  CCharacterSessionObjectPacketHandler();
  virtual ~CCharacterSessionObjectPacketHandler();
  virtual unsigned int GetObjectID();
  virtual int Process();
};

class CCharacterSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  /* 0028 */ char hiddenMembers_0028[0x28];
  /* 0050 */ int m_SID;
  /* 0054 */ CCharacterSessionObjectPacketHandler m_PacketHandler;
  /* 0064 */ NStreamObject* m_cpStream;
  /* 0068 */ char hiddenMembers_0068[0x44];
  /* 00AC */ NIPAddr m_IPAddr;
  /* 00B4 */ char hiddenMembers_00B4[0x8];
  /* 00BC */ unsigned int m_SessionID;
  /* 00C0 */ char hiddenMembers_00C0[0x4];

  // INLINED
  int GetSID() const {
    return m_SID;
  }
  NIPAddr GetIPAddr();
  void Init(NStreamObject* in_cpStream, const unsigned long in_IP, const int in_SID, const std::string in_ServerName);
  bool Process();
  bool Send(const void* in_pData, const unsigned int in_Len);
};

static_assert(sizeof(CCharacterSessionObject) == 0xC4, "");

#pragma pack(push, 1)
struct PACKET_AH_DISCONNECT {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int AID;
  /* 0006 */ unsigned char reason;
};
#pragma pack(pop)

// GLOBAL: gl_00104
CCharacterServer* CCharacterServer::m_cpSelf = nullptr;

// OFFSET: 0x00413718
// FUNCTION: fn_00727
CCharacterServer::CCharacterServer(const std::string in_Name, const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt)
  : CServer(in_Name), m_cpAcceptThread(nullptr), m_cpSessionObjectMgr(nullptr), m_SessionCount(0) {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  if (Create(in_IPAddr, in_Port, in_MaxSessionCnt)) {
    m_bOK = true;
  }
}

// OFFSET: 0x004137F0
// FUNCTION: fn_00728
CCharacterServer::~CCharacterServer() {
  Destroy();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x004138A4
// FUNCTION: fn_00730
void CCharacterServer::BroadCast(const void* in_pData, const unsigned int in_Len) {
  for (auto iter = m_SessionObjectContainer.begin(); iter != m_SessionObjectContainer.end(); ++iter) {
    iter->second->Send(in_pData, in_Len);
  }
}

// OFFSET: 0x004138DA
// FUNCTION: fn_00731
bool CCharacterServer::Create(const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt) {
  if (!CCharacterServerPacketLengthMgr::CreateInstance()) {
    return false;
  }

  m_cpSessionObjectMgr = new (std::nothrow) CCharacterSessionObjectMgr(in_MaxSessionCnt);
  if (m_cpSessionObjectMgr == nullptr) {
    return false;
  }
  if (!m_cpSessionObjectMgr->isOK()) {
    delete m_cpSessionObjectMgr;
    m_cpSessionObjectMgr = nullptr;
    return false;
  }

  m_cpAcceptThread = new (std::nothrow) CCharacterServerAcceptThread(GetMyID(), in_IPAddr, in_Port);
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

// OFFSET: 0x004139BD
// FUNCTION: fn_00732
bool CCharacterServer::CreateInstance() {
  SSERVERINFO info;
  SecureZeroMemory(&info, sizeof(info));
  CServerInfoList::m_cpSelf->GetServerInfo(&info, CAccountConfig::m_cpSelf->m_nSID);
  NIPAddr ip(info.m_dwPrivateIP);
  const int port = info.m_nPrivatePort;
  CEnterTraceLog::m_cpSelf->WriteFmt(
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
      "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharacterserver.cpp",
      114, "CHARACTER SERVER SERVER PORT[%d] OPEN...", port);

  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CCharacterServer(std::string("CharacterServer", 15), ip, port, 100);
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

// OFFSET: 0x00413AD4
// FUNCTION: fn_00733
void CCharacterServer::Destroy() {
  if (m_cpAcceptThread != nullptr) {
    delete m_cpAcceptThread;
    m_cpAcceptThread = nullptr;
  }

  if (m_cpSessionObjectMgr != nullptr) {
    delete m_cpSessionObjectMgr;
    m_cpSessionObjectMgr = nullptr;
  }

  CCharacterServerPacketLengthMgr::DestroyInstance();
}

// OFFSET: 0x00413B00
// FUNCTION: fn_03284
void CCharacterServer::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00413B19
// FUNCTION: fn_00734
NIPAddr CCharacterSessionObject::GetIPAddr() {
  return m_IPAddr;
}

// OFFSET: 0x00413B4E
// FUNCTION: fn_00735
void CCharacterServer::ProcessMessage() {
  if (WaitForSingleObject(m_MessageQueue.GetSemaphoreHandle(), 0) == WAIT_OBJECT_0) {
    auto ret = m_MessageQueue.Get();
    if (std::get<0>(ret) == true && std::get<1>(ret) == MSG_ACCEPT) {
      OnAccept(static_cast<SOCKET>(std::get<2>(ret)), std::get<3>(ret));
    }
  }
}

// OFFSET: 0x00413B91
// FUNCTION: fn_00736
void CCharacterServer::OnAccept(const SOCKET in_Socket, const unsigned long in_IP) {
  const int sid = CServerInfoList::m_cpSelf->GetSID(in_IP, 2);
  NStreamObject* cpStream = NStreamObjectMgr::m_cpSelf->Alloc(0x5000, 0x19000);
  if (cpStream == nullptr) {
    closesocket(in_Socket);
    return;
  }

  CCharacterSessionObject* cpSession = m_cpSessionObjectMgr->GetSession();
  if (cpSession == nullptr) {
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(cpStream);
    return;
  }

  cpStream->Init(&cpSession->m_PacketHandler, &s_characterServerStreamOperationPacketLength);
  cpSession->Init(cpStream, in_IP, sid, CServerInfoList::m_cpSelf->GetServerName(sid));

  auto result = m_SessionObjectContainer.insert(std::map<__int64, CCharacterSessionObject*>::value_type(cpSession->m_SessionID, cpSession));
  if (!result.second) {
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(cpStream);
    m_cpSessionObjectMgr->Put(cpSession);
    return;
  }

  if (!cpStream->Open(in_Socket)) {
    m_SessionObjectContainer.erase(result.first);
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(cpStream);
    m_cpSessionObjectMgr->Put(cpSession);
    return;
  }

  NOutputTextMgr::InsertFmt(
      NOutputTextMgr::m_cpSelf, "[%s] accept session object( %s )", cpSession->GetName().c_str(), NIPAddrcnv(cpSession->GetIPAddr()));
}

// OFFSET: 0x00413D14
// FUNCTION: fn_00737
void CCharacterServer::Process() {
  ProcessMessage();

  m_SessionCount = m_SessionObjectContainer.size();
  std::vector<CCharacterSessionObject*> deleteList;
  for (auto iter = m_SessionObjectContainer.begin(); iter != m_SessionObjectContainer.end(); ++iter) {
    CCharacterSessionObject* cpSession = iter->second;
    if (!cpSession->Process()) {
      deleteList.push_back(cpSession);
    }
  }

  for (auto iter = deleteList.begin(); iter != deleteList.end(); ++iter) {
    CCharacterSessionObject* cpSession = *iter;
    std::map<__int64, CCharacterSessionObject*>::const_iterator mapIter = m_SessionObjectContainer.find(cpSession->m_SessionID);
    if (mapIter != m_SessionObjectContainer.end()) {
      NOutputTextMgr::InsertFmt(
          NOutputTextMgr::m_cpSelf, "[%s] disconnect session object( %s )", cpSession->GetName().c_str(), NIPAddrcnv(cpSession->GetIPAddr()));
      m_SessionObjectContainer.erase(mapIter);
      NStreamObjectMgr::m_cpSelf->Free(cpSession->m_cpStream);
      m_cpSessionObjectMgr->Put(cpSession);
    }
  }
}

// OFFSET: 0x00413E6E
// FUNCTION: fn_00738
bool CCharacterServer::Send(const int in_SID, const void* in_pData, const unsigned int in_Len) {
  for (auto iter = m_SessionObjectContainer.begin(); iter != m_SessionObjectContainer.end(); ++iter) {
    CCharacterSessionObject* cpObject = iter->second;
    if (in_SID == cpObject->GetSID()) {
      return cpObject->Send(in_pData, in_Len);
    }
  }
  return false;
}

// OFFSET: 0x00413EAF
// FUNCTION: fn_00739
void CCharacterServer::SendDisconnect(const char* in_pSourceFileName, const int in_SourceLineNum, const unsigned int in_AID, const unsigned char in_Reason) {
  PACKET_AH_DISCONNECT packet;
  packet.PacketType = 0x290D;
  packet.AID = in_AID;
  packet.reason = in_Reason;
  BroadCast(&packet, sizeof(packet));
}

// FOLDED: fn_00628
void CCharacterServer::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// FOLDED: fn_00629
bool CCharacterServer::Start() {
  if (!m_cpAcceptThread->Start()) {
    return false;
  }
  return true;
}

// FOLDED: fn_00630
void CCharacterServer::Stop() {
  m_cpAcceptThread->End();
}
