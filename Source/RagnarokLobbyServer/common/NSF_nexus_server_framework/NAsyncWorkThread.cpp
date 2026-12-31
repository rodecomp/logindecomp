#include "NAsyncWorkThread.h"
#include "NAsyncWork.h"
#include "NAsyncWorkPtr.h"
#include "NAsyncWorkRequestQueue.h"
#include "NAsyncWorkResponseQueue.h"
#include "NMessageMgr.h"

// OFFSET: 0x0043C374
// FUNCTION: fn_01824
NAsyncWorkThread::NAsyncWorkThread(NAsyncWorkRequestQueue* in_cpRequestQueue, NAsyncWorkResponseQueue* in_cpResponseQueue)
  : NObject(), NInter(), NThread("AsyncWorkThread"), m_MessageQueue(), m_cpRequestQueue(in_cpRequestQueue), m_cpResponseQueue(in_cpResponseQueue) {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(this->GetMyID(), this);
  m_bOK = true;
}

// OFFSET: 0x0043C411
// FUNCTION: fn_01825
NAsyncWorkThread::~NAsyncWorkThread() {
  NMessageMgr::m_cpSelf->Remove(this->GetMyID(), this);
}

// OFFSET: 0x0043C4D7
// FUNCTION: fn_01829
void NAsyncWorkThread::PostThreadQuitMessage() {
  m_MessageQueue.Put(MSG_THREAD_QUIT, 0, 0);
}

// OFFSET: 0x0043C4E9
// FUNCTION: fn_01830
void NAsyncWorkThread::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x0043C4F5
// FUNCTION: fn_01831
bool NAsyncWorkThread::Start() {
  return NThread::Begin();
}

// OFFSET: 0x0043C4FD
// FUNCTION: fn_01832
void NAsyncWorkThread::Stop() {
  NThread::End();
}

// OFFSET: 0x0043C505
// FUNCTION: fn_01833
unsigned int NAsyncWorkThread::ThreadFunction() {
  while (true) {
    HANDLE handles[2];
    handles[0] = m_MessageQueue.GetSemaphoreHandle();
    handles[1] = m_cpRequestQueue->GetSemaphoreHandle();

    const DWORD ret = WaitForMultipleObjects(2, handles, FALSE, INFINITE);
    if (ret == WAIT_OBJECT_0) {
      std::tuple<bool, const unsigned int, const unsigned int, const unsigned int> msg = m_MessageQueue.Get();
      if (std::get<0>(msg) == true && std::get<1>(msg) == MSG_THREAD_QUIT) {
        return 0;
      }
    } else if (ret == WAIT_OBJECT_0 + 1) {
      NAsyncWorkPtr work = m_cpRequestQueue->Get();
      if (work.Get() != nullptr) {
        const unsigned __int64 identity = work.Get()->m_Identity;
        if (work.Get()->Execute()) {
          m_cpRequestQueue->RePut(work);
        } else {
          m_cpResponseQueue->Put(work);
        }
        m_cpRequestQueue->Complete(identity);
      }
    }
  }
}
