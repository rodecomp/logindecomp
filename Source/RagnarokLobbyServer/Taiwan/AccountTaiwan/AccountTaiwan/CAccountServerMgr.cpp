#include "CAccountServerMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"

#include <new>

// GLOBAL: gl_00052
CAccountServerMgr* CAccountServerMgr::m_cpSelf = nullptr;

// OFFSET: 0x0040A33E
// FUNCTION: fn_00394
CAccountServerMgr::CAccountServerMgr() : NThread(std::string("CAccountServerMgr", sizeof("CAccountServerMgr") - 1)), m_bOK(false) {
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  m_bOK = true;
}

// OFFSET: 0x0040A5F5
// FUNCTION: fn_00403
CAccountServerMgr::~CAccountServerMgr() {
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x0040A7E7
// FUNCTION: fn_00411
bool CAccountServerMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAccountServerMgr();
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

// OFFSET: 0x0040A851
// FUNCTION: fn_00412
void CAccountServerMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040A995
// FUNCTION: fn_00418
void CAccountServerMgr::PostThreadQuitMessage() {
  m_MessageQueue.Put(MSG_THREAD_QUIT, 0, 0);
}

// OFFSET: 0x0040A9A7
// FUNCTION: fn_00419
void CAccountServerMgr::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x0040A9B3
// FUNCTION: fn_00420
bool CAccountServerMgr::Start() {
  if (!NThread::Begin()) {
    return false;
  }
  return true;
}
