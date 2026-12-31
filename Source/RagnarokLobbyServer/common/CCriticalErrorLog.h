#pragma once

#include "NFileLog.h"

class CCriticalErrorLog : public NFileLog {
public:
  static CCriticalErrorLog* m_cpSelf;

  static bool CreateInstance();

  CCriticalErrorLog();
  virtual ~CCriticalErrorLog();
};
