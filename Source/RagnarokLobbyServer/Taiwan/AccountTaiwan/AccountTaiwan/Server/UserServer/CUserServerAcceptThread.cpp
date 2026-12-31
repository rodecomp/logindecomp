#include "CUserServerAcceptThread.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"

// OFFSET: 0x00416743
// FUNCTION: fn_00859
CUserServerAcceptThread::CUserServerAcceptThread(const unsigned int in_ParentID, const NIPAddr in_IPAddr, const int in_Port)
  : NThread(std::string("UserServerAcceptThread", 22)), m_ParentID(in_ParentID), m_IPAddr(in_IPAddr), m_Port(in_Port), m_Socket(INVALID_SOCKET) {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  if (Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x00416823
// FUNCTION: fn_00860
CUserServerAcceptThread::~CUserServerAcceptThread() {
  End();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x004168FD
// FUNCTION: fn_00864
bool CUserServerAcceptThread::Create() {
  m_Socket = WSASocket(AF_INET, SOCK_STREAM, 0, nullptr, 0, WSA_FLAG_OVERLAPPED);
  if (m_Socket == INVALID_SOCKET) {
    return false;
  }

  sockaddr_in sa = {};
  sa.sin_family = AF_INET;
  sa.sin_addr.s_addr = m_IPAddr;
  sa.sin_port = htons(static_cast<unsigned short>(m_Port));
  if (bind(m_Socket, reinterpret_cast<sockaddr*>(&sa), sizeof(sa)) == SOCKET_ERROR) {
    return false;
  }
  if (listen(m_Socket, 100) == SOCKET_ERROR) {
    return false;
  }

  NOutputTextMgr::InsertFmt(NOutputTextMgr::m_cpSelf, "[UserServer] listen %s:%d", NIPAddrcnv(m_IPAddr), m_Port);
  CCriticalErrorLog::GetObj()->WriteFmt(
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\"
      "ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\cuserserveracceptthread.cpp",
      52, "[UserServer] listen %s:%d", NIPAddrcnv(m_IPAddr), m_Port);
  return true;
}

// OFFSET: 0x00416A03
// FUNCTION: fn_00865
void CUserServerAcceptThread::PostThreadQuitMessage() {
  if (m_Socket != INVALID_SOCKET) {
    closesocket(m_Socket);
    m_Socket = INVALID_SOCKET;
  }

  m_MessageQueue.Put(MSG_THREAD_QUIT, 0, 0);
}

// OFFSET: 0x00416A32
// FUNCTION: fn_00866
unsigned int CUserServerAcceptThread::ThreadFunction() {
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
        NMessageMgr::m_cpSelf->Post(m_ParentID, MSG_ACCEPT, sock, sa.sin_addr.s_addr);
      }
    }
  }
  return 0;
}

// FOLDED: fn_00650
void CUserServerAcceptThread::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// FOLDED: fn_00651
void CUserServerAcceptThread::End() {
  if (m_Socket != INVALID_SOCKET) {
    closesocket(m_Socket);
    m_Socket = INVALID_SOCKET;
  }

  NThread::End();
}

// FOLDED: fn_00420
bool CUserServerAcceptThread::Start() {
  if (!NThread::Begin()) {
    return false;
  }
  return true;
}
