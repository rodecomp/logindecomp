#include "NAsyncWorkThread.h"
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
