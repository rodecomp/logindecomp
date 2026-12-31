#include "CAccountServerMgr.h"
#include "CAccountConfig.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"

#include <new>

// GLOBAL: gl_00151
const char* g_LoginDSN = "nlogin";

// GLOBAL: gl_00152
const char* g_UserCountLogDSN = "usercountlog";

// GLOBAL: gl_00153
const char* g_ConnectLogDSN = "connectlog";

// GLOBAL: gl_00154
const char* g_GlobalDSN = "global";

// GLOBAL: gl_00155
const char* g_BSSAgencyDSN = "BSSAgency";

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

// OFFSET: 0x0040A869
// FUNCTION: fn_00413
std::string CAccountConfig::GetBSSAgencyDBPasswd() const {
  return m_BSSAgencyDBPasswd;
}

// OFFSET: 0x0040A8A5
// FUNCTION: fn_00414
std::string CAccountConfig::GetGlobalInfoDBPasswd() const {
  return m_GlobalInfoDBPasswd;
}

// OFFSET: 0x0040A8E1
// FUNCTION: fn_00415
std::string CAccountConfig::GetLogDBPasswd() const {
  return m_LogDBPasswd;
}

// OFFSET: 0x0040A91D
// FUNCTION: fn_00416
std::string CAccountConfig::GetWUCSDBPasswd() const {
  return m_WUCSDBPasswd;
}

// OFFSET: 0x0040A959
// FUNCTION: fn_00417
std::string CAccountConfig::GetLoginDBPasswd() const {
  return m_LoginDBPasswd;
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
