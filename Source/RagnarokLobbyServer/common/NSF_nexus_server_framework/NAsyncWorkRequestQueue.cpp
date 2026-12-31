#include "NAsyncWorkRequestQueue.h"
#include "NAsyncWork.h"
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

// OFFSET: 0x0043BCDF
// FUNCTION: fn_01803
NAsyncWorkPtr NAsyncWorkRequestQueue::Get() {
  NSyncObject sync(m_CS);

  if (m_RequestQueue.empty()) {
    return NAsyncWorkPtr(nullptr, "");
  }

  int cnt = 1;
  for (std::list<NAsyncWorkPtr>::iterator iter = m_RequestQueue.begin(); iter != m_RequestQueue.end(); ++iter, ++cnt) {
    if (cnt > 40) {
      break;
    }

    const __int64 identity = iter->Get()->m_Identity;
    if (std::find(m_RunningWorkList.begin(), m_RunningWorkList.end(), identity) == m_RunningWorkList.end()) {
      m_RunningWorkList.push_back(identity);
      NAsyncWorkPtr work = *iter;
      m_RequestQueue.erase(iter);
      return work;
    }
  }

  ++m_WaitCount;
  return NAsyncWorkPtr(nullptr, "");
}

// OFFSET: 0x0043BE2C
// FUNCTION: fn_01804
void NAsyncWorkRequestQueue::Put(const NAsyncWorkPtr& in_Work) {
  NSyncObject sync(m_CS);
  m_RequestQueue.push_back(in_Work);
  ReleaseSemaphore(m_hSemaphore, 1, nullptr);
}

// OFFSET: 0x0043BE78
// FUNCTION: fn_01805
void NAsyncWorkRequestQueue::RePut(const NAsyncWorkPtr& in_Work) {
  NSyncObject sync(m_CS);
  m_RequestQueue.push_front(in_Work);
  ReleaseSemaphore(m_hSemaphore, 1, nullptr);
}
