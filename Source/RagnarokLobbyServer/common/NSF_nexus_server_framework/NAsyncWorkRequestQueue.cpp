#include "NAsyncWorkRequestQueue.h"
#include "NSyncObject.h"

#include <algorithm>

// OFFSET: 0x0043B9BD
// FUNCTION: fn_01793
NAsyncWorkRequestQueue::NAsyncWorkRequestQueue() : m_WaitCount(0), m_hSemaphore(nullptr), m_bOK(false) {
  InitializeCriticalSection(&m_CS);
  m_hSemaphore = CreateSemaphoreA(nullptr, 0, 0x7FFFFFFF, "");
  if (m_hSemaphore != nullptr) {
    m_bOK = true;
  }
}

// OFFSET: 0x0043BBC9
// FUNCTION: fn_01800
NAsyncWorkRequestQueue::~NAsyncWorkRequestQueue() {
  if (m_hSemaphore != nullptr) {
    CloseHandle(m_hSemaphore);
    m_hSemaphore = nullptr;
  }
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x0043BC64
// FUNCTION: fn_01802
void NAsyncWorkRequestQueue::Complete(const unsigned __int64 in_Key) {
  NSyncObject sync(m_CS);

  std::list<unsigned __int64>::iterator iter = std::find(m_RunningWorkList.begin(), m_RunningWorkList.end(), in_Key);
  if (iter != m_RunningWorkList.end()) {
    m_RunningWorkList.erase(iter);
  }

  if (m_WaitCount != 0) {
    --m_WaitCount;
    ReleaseSemaphore(m_hSemaphore, 1, nullptr);
  }
}
