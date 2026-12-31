#pragma once

#include "NFileLog.h"

class CCriticalErrorLog : public NFileLog {
public:
  static CCriticalErrorLog* m_cpSelf;

  static bool CreateInstance();
  // INLINED
  static CCriticalErrorLog* GetObj() {
    return m_cpSelf;
  }

  CCriticalErrorLog();
  virtual ~CCriticalErrorLog();
};
