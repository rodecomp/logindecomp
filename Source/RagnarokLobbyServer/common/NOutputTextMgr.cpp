#include "NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <new>

// GLOBAL: gl_00027
NOutputTextMgr* NOutputTextMgr::m_cpSelf = nullptr;

// OFFSET: 0x0041F4E0
// FUNCTION: fn_01065
NOutputTextMgr::NOutputTextMgr() : m_LineCnt(0) {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  m_bOK = true;
}

// OFFSET: 0x0041F62D
// FUNCTION: fn_01070
NOutputTextMgr::~NOutputTextMgr() {
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x0041F701
// FUNCTION: fn_01073
bool NOutputTextMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) NOutputTextMgr();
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

// OFFSET: 0x0041F76B
// FUNCTION: fn_01074
void NOutputTextMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0041F783
// FUNCTION: fn_01075
unsigned int NOutputTextMgr::GetMaxLineCnt() {
  NSyncObject sync(m_CS);
  return m_LineCnt;
}
