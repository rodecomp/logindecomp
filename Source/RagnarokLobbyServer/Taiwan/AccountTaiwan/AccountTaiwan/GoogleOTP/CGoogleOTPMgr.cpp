#include "CGoogleOTPMgr.h"

#include <new>

extern "C" __declspec(dllimport) int curl_global_init(long flags);

// GLOBAL: gl_00031
CGoogleOTPMgr* CGoogleOTPMgr::m_cpSelf = nullptr;

// OFFSET: 0x00410CEC
// FUNCTION: fn_00595
CGoogleOTPMgr::CGoogleOTPMgr() {
  m_bOK = false;
  curl_global_init(3);
  m_bOK = true;
}

// OFFSET: 0x00410D2D
// FUNCTION: fn_00597
bool CGoogleOTPMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CGoogleOTPMgr();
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

// OFFSET: 0x00410D97
// FUNCTION: fn_00598
void CGoogleOTPMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}
