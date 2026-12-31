#include "CAdminServerAcceptThread.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"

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

// FOLDED: fn_00420
bool CAdminServerAcceptThread::Start() {
  if (!NThread::Begin()) {
    return false;
  }
  return true;
}
