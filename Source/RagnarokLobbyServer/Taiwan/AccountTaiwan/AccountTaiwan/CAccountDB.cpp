#include "CAccountDB.h"

#include <new>

// GLOBAL: gl_00039
CAccountDB* CAccountDB::m_cpSelf = nullptr;

// OFFSET: 0x00406AAB
// FUNCTION: fn_00218
bool CAccountDB::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAccountDB();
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

// OFFSET: 0x00406B18
// FUNCTION: fn_00219
void CAccountDB::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}
