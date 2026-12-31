#include <WinSock2.h>
#include <new>
#include "NNetworkWorkThread.h"
#include "NNetworkMgr.h"
#include "NStreamObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"

// OFFSET: 0x0043B618
// FUNCTION: fn_01779
NNetworkWorkThread::NNetworkWorkThread() : NThread("NetworkWorkThread") {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(this->GetMyID(), this);
  m_bOK = true;
}

// OFFSET: 0x0043B6AC
// FUNCTION: fn_01780
NNetworkWorkThread::~NNetworkWorkThread() {
  NMessageMgr::m_cpSelf->Remove(this->GetMyID(), this);
}

// OFFSET: 0x0043B740
// FUNCTION: fn_01781
void* NNetworkWorkThread::ScalarDeletingDestructor_NInter(unsigned char flags) {
  return reinterpret_cast<NNetworkWorkThread*>(reinterpret_cast<char*>(this) - sizeof(NThread))->ScalarDeletingDestructor(flags);
}

// OFFSET: 0x0043B748
// FUNCTION: fn_01782
void* NNetworkWorkThread::ScalarDeletingDestructor_NObject(unsigned char flags) {
  return reinterpret_cast<NNetworkWorkThread*>(reinterpret_cast<char*>(this) - (sizeof(NThread) + sizeof(NInter)))->ScalarDeletingDestructor(flags);
}

// OFFSET: 0x0043B750
// FUNCTION: fn_01783
void* NNetworkWorkThread::ScalarDeletingDestructor(unsigned char flags) {
  this->NNetworkWorkThread::~NNetworkWorkThread();
  if (flags & 1) {
    ::operator delete(this, sizeof(NNetworkWorkThread));
  }
  return this;
}

// FOLDED: fn_00420
bool NNetworkWorkThread::Start() {
  if (!this->Begin()) {
    return false;
  }
  return true;
}

// OFFSET: 0x0043B772
// FUNCTION: fn_01784
void NNetworkWorkThread::PostThreadQuitMessage() {
  m_messageQueue.Put(0x10000, 0, 0);
}

// OFFSET: 0x0043B784
// FUNCTION: fn_01785
unsigned int NNetworkWorkThread::ThreadFunction() {
  bool quit = false;
  while (!quit) {
    if (WaitForSingleObject(m_messageQueue.GetSemaphoreHandle(), 0) == WAIT_OBJECT_0) {
      std::tuple<bool, const unsigned int, const unsigned int, const unsigned int> message = m_messageQueue.Get();
      if (std::get<0>(message) == true && std::get<1>(message) == 0x10000) {
        quit = true;
      }
    } else {
      DWORD bytes = 0;
      ULONG_PTR key = 0;
      NStreamObject::Operation* operation = nullptr;
      BOOL result = GetQueuedCompletionStatus(NNetworkMgr::m_cpSelf->GetCompletionPort(), &bytes, &key, reinterpret_cast<LPOVERLAPPED*>(&operation), INFINITE);
      if (operation != nullptr && operation->stream != nullptr && operation->stream->m_completionKey == key) {
        operation->stream->OnComplete(result == TRUE, bytes, operation);
      }
    }
  }
  return 0;
}
