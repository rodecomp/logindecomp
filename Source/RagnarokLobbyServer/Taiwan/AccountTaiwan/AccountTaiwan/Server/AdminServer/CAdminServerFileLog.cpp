#include "CAdminServerFileLog.h"

#include <new>

// GLOBAL: gl_00029
CAdminServerFileLog* CAdminServerFileLog::m_cpSelf = nullptr;

// OFFSET: 0x0041232C
// FUNCTION: fn_00659
CAdminServerFileLog::CAdminServerFileLog() : NFileLog("logs", "Admin", true) {
}

// OFFSET: 0x00412364
// FUNCTION: fn_00660
CAdminServerFileLog::~CAdminServerFileLog() {
}

// OFFSET: 0x004123A6
// FUNCTION: fn_00661
void* CAdminServerFileLog::ScalarDeletingDestructor(unsigned char flags) {
  this->CAdminServerFileLog::~CAdminServerFileLog();
  if (flags & 1) {
    ::operator delete(this, sizeof(CAdminServerFileLog));
  }
  return this;
}

// OFFSET: 0x004123CB
// FUNCTION: fn_00662
bool CAdminServerFileLog::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAdminServerFileLog();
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

// OFFSET: 0x00412438
// FUNCTION: fn_03285
void CAdminServerFileLog::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}
