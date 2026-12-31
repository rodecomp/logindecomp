#include "CCharacterServerAcceptThread.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"

// OFFSET: 0x00413ED8
// FUNCTION: fn_00740
CCharacterServerAcceptThread::CCharacterServerAcceptThread(const unsigned int in_ParentID, const NIPAddr in_IPAddr, const int in_Port)
  : NThread(std::string("CharacterServerAcceptThread", 27)), m_ParentID(in_ParentID), m_IPAddr(in_IPAddr), m_Port(in_Port), m_Socket(INVALID_SOCKET) {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  if (Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x00413FB8
// FUNCTION: fn_00741
CCharacterServerAcceptThread::~CCharacterServerAcceptThread() {
  End();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x00414198
// FUNCTION: fn_00746
void CCharacterServerAcceptThread::PostThreadQuitMessage() {
  if (m_Socket != INVALID_SOCKET) {
    closesocket(m_Socket);
    m_Socket = INVALID_SOCKET;
  }

  m_MessageQueue.Put(MSG_THREAD_QUIT, 0, 0);
}

// OFFSET: 0x004141C7
// FUNCTION: fn_00747
unsigned int CCharacterServerAcceptThread::ThreadFunction() {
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
void CCharacterServerAcceptThread::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// FOLDED: fn_00420
bool CCharacterServerAcceptThread::Start() {
  if (!NThread::Begin()) {
    return false;
  }
  return true;
}

// FOLDED: fn_00651
void CCharacterServerAcceptThread::End() {
  if (m_Socket != INVALID_SOCKET) {
    closesocket(m_Socket);
    m_Socket = INVALID_SOCKET;
  }

  NThread::End();
}
