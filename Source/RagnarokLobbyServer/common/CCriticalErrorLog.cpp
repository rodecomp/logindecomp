#include "CCriticalErrorLog.h"

#include <new>

// GLOBAL: gl_00013
CCriticalErrorLog* CCriticalErrorLog::m_cpSelf = nullptr;

// OFFSET: 0x0041979B
// FUNCTION: fn_00956
CCriticalErrorLog::CCriticalErrorLog() : NFileLog("logs", "CriticalError", true) {
}

// OFFSET: 0x004197D3
// FUNCTION: fn_00957
CCriticalErrorLog::~CCriticalErrorLog() {
}

// OFFSET: 0x0041983A
// FUNCTION: fn_00959
bool CCriticalErrorLog::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CCriticalErrorLog();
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

// OFFSET: 0x004198A7
// FUNCTION: fn_03277
void CCriticalErrorLog::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}
