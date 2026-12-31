#include "CAdminServerConfig.h"

#include <algorithm>
#include <new>

// GLOBAL: gl_00103
CAdminServerConfig* CAdminServerConfig::m_cpSelf = nullptr;

// OFFSET: 0x004121CA
// FUNCTION: fn_00653
CAdminServerConfig::CAdminServerConfig() {
  m_bOK = true;
}

// OFFSET: 0x0041220B
// FUNCTION: fn_00654
CAdminServerConfig::~CAdminServerConfig() {
}

// OFFSET: 0x00412282
// FUNCTION: fn_00656
bool CAdminServerConfig::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAdminServerConfig();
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

// OFFSET: 0x004122EC
// FUNCTION: fn_00657
void CAdminServerConfig::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00412304
// FUNCTION: fn_00658
bool CAdminServerConfig::IsAllowed(const NIPAddr& in_IPAddr) {
  return std::find(m_allowList.begin(), m_allowList.end(), in_IPAddr) != m_allowList.end();
}

// OFFSET: 0x00405F74
// FUNCTION: fn_00199
void CAdminServerConfig::AddAllow(const NIPAddr in_IPAddr) {
  m_allowList.push_back(in_IPAddr);
}

// OFFSET: 0x00411724
// FUNCTION: fn_00622
NIPAddr CAdminServerConfig::GetIPAddr() const {
  return m_IPAddr;
}

// OFFSET: 0x00406605
// FUNCTION: fn_00206
void CAdminServerConfig::SetListen(const NIPAddr in_IPAddr, const int in_port) {
  m_IPAddr = in_IPAddr;
  m_port = in_port;
}
