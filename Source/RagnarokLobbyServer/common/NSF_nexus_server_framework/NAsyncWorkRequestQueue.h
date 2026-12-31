#pragma once

#include "NAsyncWorkPtr.h"
#include <windows.h>
#include <list>

class NAsyncWorkRequestQueue {
public:
  /* 0004 */ std::list<NAsyncWorkPtr> m_RequestQueue;
  /* 000C */ std::list<unsigned __int64> m_RunningWorkList;
  /* 0014 */ int m_WaitCount;
  /* 0018 */ HANDLE m_hSemaphore;
  /* 001C */ CRITICAL_SECTION m_CS;
  /* 0034 */ bool m_bOK;

  NAsyncWorkRequestQueue();
  virtual ~NAsyncWorkRequestQueue();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  // INLINED
  HANDLE GetSemaphoreHandle() const {
    return m_hSemaphore;
  }
  void Complete(const unsigned __int64 in_Key);
  NAsyncWorkPtr Get();
  void Put(const NAsyncWorkPtr& in_Work);
  void RePut(const NAsyncWorkPtr& in_Work);
};

static_assert(sizeof(NAsyncWorkRequestQueue) == 0x38, "");
