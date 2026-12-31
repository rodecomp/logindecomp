#include "CBSSAuthTokenMgr.h"

#include <new>

// GLOBAL: gl_00030
CBSSAuthTokenMgr* CBSSAuthTokenMgr::m_cpSelf = nullptr;

// OFFSET: 0x004103F8
// FUNCTION: fn_00579
bool CBSSAuthTokenMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CBSSAuthTokenMgr();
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

// OFFSET: 0x00410465
// FUNCTION: fn_00580
void CBSSAuthTokenMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}
