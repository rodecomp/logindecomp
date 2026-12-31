#include "CConnectionIPRestriction.h"

#include <new>

// GLOBAL: gl_00049
CConnectionIPRestriction* CConnectionIPRestriction::m_cpSelf = nullptr;

// OFFSET: 0x00407F71
// FUNCTION: fn_00276
CConnectionIPRestriction::CConnectionIPRestriction() {
  m_bOK = true;
}

// OFFSET: 0x004080F5
// FUNCTION: fn_00282
CConnectionIPRestriction::~CConnectionIPRestriction() {
}

// OFFSET: 0x0040822D
// FUNCTION: fn_00285
bool CConnectionIPRestriction::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CConnectionIPRestriction();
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

// OFFSET: 0x00408297
// FUNCTION: fn_00286
void CConnectionIPRestriction::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}
