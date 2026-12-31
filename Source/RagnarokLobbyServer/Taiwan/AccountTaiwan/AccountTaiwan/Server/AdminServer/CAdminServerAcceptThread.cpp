#include "CAdminServerAcceptThread.h"
#include "CAdminServerConfig.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"

const char* fn_01133(const NIPAddr in_IP);

// OFFSET: 0x00411D9B
// FUNCTION: fn_00643
CAdminServerAcceptThread::CAdminServerAcceptThread(const unsigned int in_ParentID, const NIPAddr in_IPAddr, const int in_Port)
  : NThread(std::string("AdminServerAcceptThread", 23)), m_ParentID(in_ParentID), m_IPAddr(in_IPAddr), m_Port(in_Port), m_Socket(INVALID_SOCKET) {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  if (Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x00411E7B
// FUNCTION: fn_00644
CAdminServerAcceptThread::~CAdminServerAcceptThread() {
  End();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x00411F55
// FUNCTION: fn_00648
bool CAdminServerAcceptThread::Create() {
  m_Socket = WSASocket(AF_INET, SOCK_STREAM, 0, nullptr, 0, WSA_FLAG_OVERLAPPED);
  if (m_Socket == INVALID_SOCKET) {
    return false;
  }

  sockaddr_in sa = {};
  sa.sin_family = AF_INET;
  sa.sin_addr.s_addr = m_IPAddr.m_IPAddr;
  sa.sin_port = htons(m_Port);

  if (bind(m_Socket, reinterpret_cast<sockaddr*>(&sa), sizeof(sa)) == SOCKET_ERROR) {
    return false;
  }
  if (listen(m_Socket, 100) == SOCKET_ERROR) {
    return false;
  }

  NOutputTextMgr::InsertFmt(NOutputTextMgr::m_cpSelf, "[AdminServer] listen %s:%d", fn_01133(m_IPAddr), m_Port);
  CCriticalErrorLog::m_cpSelf->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminserveracceptthread.cpp", 52, "[AdminServer] listen %s:%d", fn_01133(m_IPAddr), m_Port);
  return true;
}

// OFFSET: 0x0041205B
// FUNCTION: fn_00649
void CAdminServerAcceptThread::PostThreadQuitMessage() {
  if (m_Socket != INVALID_SOCKET) {
    closesocket(m_Socket);
    m_Socket = INVALID_SOCKET;
  }

  m_MessageQueue.Put(MSG_THREAD_QUIT, 0, 0);
}

// OFFSET: 0x0041208A
// FUNCTION: fn_00650
void CAdminServerAcceptThread::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x00412096
// FUNCTION: fn_00651
void CAdminServerAcceptThread::End() {
  if (m_Socket != INVALID_SOCKET) {
    closesocket(m_Socket);
    m_Socket = INVALID_SOCKET;
  }

  NThread::End();
}

// OFFSET: 0x004120BA
// FUNCTION: fn_00652
unsigned int CAdminServerAcceptThread::ThreadFunction() {
  bool bQuit = false;
  while (!bQuit) {
    if (WaitForSingleObject(m_MessageQueue.GetSemaphoreHandle(), 0) == WAIT_OBJECT_0) {
      auto ret = m_MessageQueue.Get();
      if (std::get<0>(ret) == true && std::get<1>(ret) == MSG_THREAD_QUIT) {
        bQuit = true;
      }
    } else {
      sockaddr_in sa = {};
      int sa_len = sizeof(sa);
      SOCKET sock = WSAAccept(m_Socket, reinterpret_cast<sockaddr*>(&sa), &sa_len, nullptr, 0);
      if (sock != INVALID_SOCKET) {
        unsigned long addr = sa.sin_addr.s_addr;
        if (CAdminServerConfig::m_cpSelf->IsAllowed(NIPAddr(addr)) == true) {
          NMessageMgr::m_cpSelf->Post(m_ParentID, MSG_ACCEPT, sock, addr);
        } else {
          CCriticalErrorLog::m_cpSelf->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminserveracceptthread.cpp", 135, "[AdminServer] block un permition ipaddr %s", fn_01133(NIPAddr(addr)));
        }
      }
    }
  }
  return 0;
}

// FOLDED: fn_00420
bool CAdminServerAcceptThread::Start() {
  if (!NThread::Begin()) {
    return false;
  }
  return true;
}
