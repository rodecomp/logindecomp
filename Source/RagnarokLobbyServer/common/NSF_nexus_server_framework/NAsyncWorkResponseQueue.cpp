#include "NAsyncWorkResponseQueue.h"

// OFFSET: 0x0043C19A
// FUNCTION: fn_01819
NAsyncWorkResponseQueue::NAsyncWorkResponseQueue() : m_bOK(false) {
  InitializeCriticalSection(&m_CS);
  m_bOK = true;
}

// OFFSET: 0x0043C1E1
// FUNCTION: fn_01820
NAsyncWorkResponseQueue::~NAsyncWorkResponseQueue() {
  DeleteCriticalSection(&m_CS);
}
