#include <new>
#include "NNetworkWorkThread.h"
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
