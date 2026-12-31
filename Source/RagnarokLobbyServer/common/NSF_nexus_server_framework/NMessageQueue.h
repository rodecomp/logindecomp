#pragma once

#include <windows.h>
#include <deque>
#include <tuple>

class NMessageQueue {
public:
  class lcData {
  public:
    /* 0000 */ unsigned int m_Message;
    /* 0004 */ unsigned int m_wParam;
    /* 0008 */ unsigned int m_lParam;

    // INLINED
    lcData(const unsigned int in_Message, const unsigned int in_wParam, const unsigned int in_lParam)
      : m_Message(in_Message), m_wParam(in_wParam), m_lParam(in_lParam) {
    }
  };

  /* 0004 */ CRITICAL_SECTION m_CS;
  /* 001C */ std::deque<lcData> m_Queue;
  /* 0030 */ HANDLE m_hSemaphore;
  /* 0034 */ bool m_bOK;

  NMessageQueue();
  virtual ~NMessageQueue();

  // INLINED
  HANDLE GetSemaphoreHandle() const {
    return m_hSemaphore;
  }
  std::tuple<bool, const unsigned int, const unsigned int, const unsigned int> Get();
  void Init();
  void Put(const unsigned int in_Message, const unsigned int in_wParam, const unsigned int in_lParam);
};

static_assert(sizeof(NMessageQueue) == 0x38, "");
