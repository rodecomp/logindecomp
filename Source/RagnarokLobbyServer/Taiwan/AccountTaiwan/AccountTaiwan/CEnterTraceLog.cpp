#include "CEnterTraceLog.h"

#include <new>

// GLOBAL: gl_00014
CEnterTraceLog* CEnterTraceLog::m_cpSelf = nullptr;

// OFFSET: 0x00408607
// FUNCTION: fn_00301
CEnterTraceLog::CEnterTraceLog() : NFileLog("logs", "EnterTrace", false) {
}

// OFFSET: 0x0040863F
// FUNCTION: fn_00302
CEnterTraceLog::~CEnterTraceLog() {
}

// OFFSET: 0x004086A6
// FUNCTION: fn_00304
bool CEnterTraceLog::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CEnterTraceLog();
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

// OFFSET: 0x00408713
// FUNCTION: fn_00305
void CEnterTraceLog::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}
