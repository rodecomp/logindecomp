#pragma once

#include <windows.h>

class NSyncObject {
public:
  /* 0004 */ CRITICAL_SECTION& m_CS;

  NSyncObject(CRITICAL_SECTION& in_CS);
  virtual ~NSyncObject();
};
