#include "NStreamObject.h"
#include "NStreamObjectMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <new>

// GLOBAL: gl_00090
NStreamObjectMgr* NStreamObjectMgr::m_cpSelf = nullptr;

// OFFSET: 0x00425646
// FUNCTION: fn_01341
NStreamObjectMgr::NStreamObjectMgr() {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  m_bOK = true;
}

// OFFSET: 0x0042568D
// FUNCTION: fn_01342
NStreamObjectMgr::~NStreamObjectMgr() {
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x004256E4
// FUNCTION: fn_01343
void* NStreamObjectMgr::ScalarDeletingDestructor(unsigned char flags) {
  this->NStreamObjectMgr::~NStreamObjectMgr();
  if (flags & 1) {
    ::operator delete(this, sizeof(NStreamObjectMgr));
  }
  return this;
}

// OFFSET: 0x00425706
// FUNCTION: fn_01344
NStreamObject* NStreamObjectMgr::Alloc(int in_recvSize, int in_sendSize) {
  NSyncObject sync(m_CS);
  NStreamObject* stream = nullptr;
  if (m_freeList.empty()) {
    stream = new (std::nothrow) NStreamObject(in_recvSize, in_sendSize);
    if (stream == nullptr) {
      return nullptr;
    }
  } else {
    stream = m_freeList.front();
    m_freeList.erase(m_freeList.begin());
  }
  stream->Init();
  return stream;
}

// OFFSET: 0x00425794
// FUNCTION: fn_01345
bool NStreamObjectMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) NStreamObjectMgr();
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  return true;
}

// OFFSET: 0x004257FE
// FUNCTION: fn_01346
void NStreamObjectMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00425816
// FUNCTION: fn_01347
void NStreamObjectMgr::Free(NStreamObject* in_stream) {
  NSyncObject sync(m_CS);
  if (in_stream != nullptr) {
    m_freeList.push_back(in_stream);
  }
}
