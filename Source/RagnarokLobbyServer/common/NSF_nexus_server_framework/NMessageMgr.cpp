#include "NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <new>

// GLOBAL: gl_00026
NMessageMgr* NMessageMgr::m_cpSelf = nullptr;

// OFFSET: 0x0041FE3A
// FUNCTION: fn_01090
NMessageMgr::NMessageMgr() {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  m_bOK = true;
}

// OFFSET: 0x0041FF10
// FUNCTION: fn_01093
NMessageMgr::~NMessageMgr() {
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x0041FF90
// FUNCTION: fn_01095
bool NMessageMgr::CreateInstance() {
  m_cpSelf = new (std::nothrow) NMessageMgr();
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

// OFFSET: 0x0041FFF1
// FUNCTION: fn_01096
void NMessageMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00420009
// FUNCTION: fn_01097
bool NMessageMgr::Insert(const unsigned int in_hID, NInter* in_cpInter) {
  NSyncObject sync(m_CS);
  return m_ObjContainer.insert(std::make_pair(in_hID, in_cpInter)).second;
}

// OFFSET: 0x00420069
// FUNCTION: fn_01098
bool NMessageMgr::Post(const unsigned int in_ToInter, const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  NSyncObject sync(m_CS);
  auto iter = m_ObjContainer.find(in_ToInter);
  if (iter == m_ObjContainer.end()) {
    return false;
  }
  iter->second->Receive(in_Msg, in_wParam, in_lParam);
  return true;
}

// OFFSET: 0x004200D3
// FUNCTION: fn_01099
void NMessageMgr::Remove(const unsigned int in_hID, NInter* in_cpInter) {
  NSyncObject sync(m_CS);
  auto iter = m_ObjContainer.find(in_hID);
  if (iter == m_ObjContainer.end()) {
    return;
  }
  if (iter->second == in_cpInter) {
    m_ObjContainer.erase(iter);
  }
}
