#pragma once

#include "NAsyncWorkPtr.h"
#include <windows.h>
#include <list>

class NAsyncWorkResponseQueue {
public:
  /* 0004 */ std::list<NAsyncWorkPtr> m_ResponseQueue;
  /* 000C */ CRITICAL_SECTION m_CS;
  /* 0024 */ bool m_bOK;

  NAsyncWorkResponseQueue();
  virtual ~NAsyncWorkResponseQueue();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(NAsyncWorkResponseQueue) == 0x28, "");
