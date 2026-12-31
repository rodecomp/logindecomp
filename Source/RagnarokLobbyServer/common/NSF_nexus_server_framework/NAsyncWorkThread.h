#pragma once

#include "NInter.h"
#include "NMessageQueue.h"
#include "NObject.h"
#include "NThread.h"

class NAsyncWorkRequestQueue;
class NAsyncWorkResponseQueue;

class NAsyncWorkThread : public NObject, public NInter, public NThread {
public:
  enum {
    MSG_THREAD_QUIT = 0x50000,
  };

  /* 0038 */ bool m_bOK;
  /* 003C */ NMessageQueue m_MessageQueue;
  /* 0074 */ NAsyncWorkRequestQueue* m_cpRequestQueue;
  /* 0078 */ NAsyncWorkResponseQueue* m_cpResponseQueue;

  NAsyncWorkThread(NAsyncWorkRequestQueue* in_cpRequestQueue, NAsyncWorkResponseQueue* in_cpResponseQueue);
  virtual ~NAsyncWorkThread();
  virtual unsigned int ThreadFunction();
  virtual void PostThreadQuitMessage();
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Start();
  void Stop();
};

static_assert(sizeof(NAsyncWorkThread) == 0x7C, "");
