#include "CUserServerPacketLengthMgr.h"

#include <new>

// GLOBAL: gl_00037
CUserServerPacketLengthMgr* CUserServerPacketLengthMgr::m_cpSelf = nullptr;

// OFFSET: 0x00416AD0
// FUNCTION: fn_00867
CUserServerPacketLengthMgr::CUserServerPacketLengthMgr() {
  m_bOK = true;
}

// OFFSET: 0x00416B03
// FUNCTION: fn_00868
CUserServerPacketLengthMgr::~CUserServerPacketLengthMgr() {
}

// OFFSET: 0x00416B71
// FUNCTION: fn_00870
bool CUserServerPacketLengthMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CUserServerPacketLengthMgr();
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

// OFFSET: 0x00416BDB
// FUNCTION: fn_03290
void CUserServerPacketLengthMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}
