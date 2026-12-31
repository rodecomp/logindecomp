#include "CPermistionIP.h"

#include <new>

// GLOBAL: gl_00070
CPermistionIP* CPermistionIP::m_cpSelf = nullptr;

// OFFSET: 0x00408BB1
// FUNCTION: fn_00314
CPermistionIP::CPermistionIP() {
  m_bEnable = false;
  m_bOK = true;
}

// OFFSET: 0x00408CB0
// FUNCTION: fn_00318
CPermistionIP::~CPermistionIP() {
}

// OFFSET: 0x00408CF6
// FUNCTION: fn_00319
bool CPermistionIP::Insert(const NIPAddr in_IP) {
  return m_Container.insert(in_IP).second;
}

// OFFSET: 0x00408D32
// FUNCTION: fn_00320
bool CPermistionIP::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CPermistionIP();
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

// OFFSET: 0x00408DA6
// FUNCTION: fn_00321
void CPermistionIP::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00408DCB
// FUNCTION: fn_00322
bool CPermistionIP::IsPermitted(const NIPAddr in_IP) {
  if (!m_bEnable) {
    return true;
  }

  std::set<NIPAddr>::iterator iter = m_Container.find(in_IP);
  return iter != m_Container.end();
}
