#include <winsock2.h>
#include "CServerMgr.h"
#include "CServer.h"
#include "AdminServer/CAdminServer.h"
#include "CharacterServer/CCharacterServer.h"
#include "UserServer/CUserServer.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"

#include <new>

// GLOBAL: gl_00110
CServerMgr* CServerMgr::m_cpSelf = nullptr;

// OFFSET: 0x00415AAC
// FUNCTION: fn_00825
CServerMgr::CServerMgr() {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  if (Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x00415C7C
// FUNCTION: fn_00831
CServerMgr::~CServerMgr() {
  Destroy();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x00415D3D
// FUNCTION: fn_00833
bool CServerMgr::Create() {
  if (!CUserServer::CreateInstance() || !Insert(CUserServer::m_cpSelf)) {
    return false;
  }

  if (!CCharacterServer::CreateInstance() || !Insert(CCharacterServer::m_cpSelf)) {
    return false;
  }

  if (!CAdminServer::CreateInstance() || !Insert(CAdminServer::m_cpSelf)) {
    return false;
  }

  return true;
}

// OFFSET: 0x00415D96
// FUNCTION: fn_00834
bool CServerMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CServerMgr();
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

// OFFSET: 0x00415E01
// FUNCTION: fn_00835
void CServerMgr::Destroy() {
  m_ServerContainer.clear();
  CUserServer::DestroyInstance();
  CCharacterServer::DestroyInstance();
}

// OFFSET: 0x00415E21
// FUNCTION: fn_00836
void CServerMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00415E73
// FUNCTION: fn_00838
bool CServerMgr::Insert(CServer* in_cpServer) {
  std::pair<stdext::hash_map<std::string, CServer*>::iterator, bool> ret =
      m_ServerContainer.insert(stdext::hash_map<std::string, CServer*>::value_type(in_cpServer->GetName(), in_cpServer));
  return ret.second;
}

// OFFSET: 0x00415EDD
// FUNCTION: fn_00839
void CServerMgr::Process() {
  for (stdext::hash_map<std::string, CServer*>::iterator iter = m_ServerContainer.begin(); iter != m_ServerContainer.end(); ++iter) {
    iter->second->Process();
  }
}

// OFFSET: 0x00415EFC
// FUNCTION: fn_00840
void CServerMgr::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x00415F08
// FUNCTION: fn_00841
bool CServerMgr::Start() {
  for (stdext::hash_map<std::string, CServer*>::iterator iter = m_ServerContainer.begin(); iter != m_ServerContainer.end(); ++iter) {
    if (!iter->second->Start()) {
      return false;
    }
  }
  return true;
}

// OFFSET: 0x00415F31
// FUNCTION: fn_00842
void CServerMgr::Stop() {
  for (stdext::hash_map<std::string, CServer*>::iterator iter = m_ServerContainer.begin(); iter != m_ServerContainer.end(); ++iter) {
    iter->second->Stop();
  }
}
