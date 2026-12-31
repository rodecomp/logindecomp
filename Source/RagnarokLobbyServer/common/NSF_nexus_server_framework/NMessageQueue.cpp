#include "NMessageQueue.h"
#include "NSyncObject.h"

// OFFSET: 0x00423475
// FUNCTION: fn_01264
NMessageQueue::NMessageQueue() : m_hSemaphore(nullptr), m_bOK(false) {
  InitializeCriticalSection(&m_CS);
  m_hSemaphore = CreateSemaphoreA(nullptr, 0, 0x7FFFFFFF, "");
  if (m_hSemaphore != nullptr) {
    m_bOK = true;
  }
}

// OFFSET: 0x0042352B
// FUNCTION: fn_01266
NMessageQueue::~NMessageQueue() {
  if (m_hSemaphore != nullptr) {
    CloseHandle(m_hSemaphore);
    m_hSemaphore = nullptr;
  }
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x004235B7
// FUNCTION: fn_01268
std::tuple<bool, const unsigned int, const unsigned int, const unsigned int> NMessageQueue::Get() {
  NSyncObject sync(m_CS);
  if (m_Queue.empty()) {
    return std::tuple<bool, const unsigned int, const unsigned int, const unsigned int>(false, 0, 0, 0);
  }

  lcData data = m_Queue.front();
  m_Queue.pop_front();
  return std::tuple<bool, const unsigned int, const unsigned int, const unsigned int>(true, data.m_Message, data.m_wParam, data.m_lParam);
}

// OFFSET: 0x00423638
// FUNCTION: fn_01269
void NMessageQueue::Init() {
  m_Queue.clear();
}

// OFFSET: 0x00423640
// FUNCTION: fn_01270
void NMessageQueue::Put(const unsigned int in_Message, const unsigned int in_wParam, const unsigned int in_lParam) {
  NSyncObject sync(m_CS);
  m_Queue.push_back(lcData(in_Message, in_wParam, in_lParam));
  ReleaseSemaphore(m_hSemaphore, 1, nullptr);
}
