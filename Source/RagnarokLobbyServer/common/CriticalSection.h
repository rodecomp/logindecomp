#pragma once

#include <windows.h>

class CCriticalSection {
public:
  /* 0000 */ CRITICAL_SECTION m_CriticalSection;

  // INLINED
  CCriticalSection() {
    InitializeCriticalSectionAndSpinCount(&m_CriticalSection, 2000);
  }
  // OFFSET: 0x0041882A
  // FUNCTION: fn_00932
  ~CCriticalSection() {
    DeleteCriticalSection(&m_CriticalSection);
  }
};
