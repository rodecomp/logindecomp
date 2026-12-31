#include "NAsyncWorkResponseQueue.h"
#include "NSyncObject.h"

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

// OFFSET: 0x0043C25A
// FUNCTION: fn_01822
std::pair<bool, NAsyncWorkPtr> NAsyncWorkResponseQueue::Get() {
  NSyncObject sync(m_CS);

  if (m_ResponseQueue.empty()) {
    return std::make_pair(false, NAsyncWorkPtr(nullptr, ""));
  }

  NAsyncWorkPtr work = m_ResponseQueue.front();
  m_ResponseQueue.pop_front();
  return std::make_pair(true, work);
}

// OFFSET: 0x0043C335
// FUNCTION: fn_01823
void NAsyncWorkResponseQueue::Put(const NAsyncWorkPtr& in_Work) {
  NSyncObject sync(m_CS);
  m_ResponseQueue.push_back(in_Work);
}
