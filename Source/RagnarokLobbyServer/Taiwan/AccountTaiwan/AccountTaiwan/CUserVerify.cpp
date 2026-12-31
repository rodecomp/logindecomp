#include "CUserVerify.h"

#include <new>

// GLOBAL: gl_00034
CUserVerify* CUserVerify::m_cpSelf = nullptr;

// OFFSET: 0x00409AC3
// FUNCTION: fn_00365
CUserVerify::CUserVerify() {
  m_bOK = true;
}

// OFFSET: 0x00409B8F
// FUNCTION: fn_00368
CUserVerify::~CUserVerify() {
}

// OFFSET: 0x00409BD4
// FUNCTION: fn_00369
CUserVerify::lcData::~lcData() {
}

// OFFSET: 0x00409C20
// FUNCTION: fn_00372
bool CUserVerify::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CUserVerify();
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

// OFFSET: 0x00409C8A
// FUNCTION: fn_00373
void CUserVerify::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}
