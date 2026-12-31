#include "CAsyncDBLogRecycleObjectPoolMgr.h"

#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncDBLog/work/CConnectDBLogWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncDBLog/work/CPeakConcurrentUserDBLogWork.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <windows.h>
#include <algorithm>
#include <deque>
#include <list>
#include <new>
#include <utility>

template <class T>
class NRecycleObjectPool : public NRecycleObjectPoolInter {
public:
  /* 0004 */ bool m_bOK;
  /* 0008 */ std::deque<NRecycleObject*> m_Queue;
  /* 001C */ std::list<NRecycleObject*> m_List;
  /* 0024 */ unsigned int m_MaxObjCnt;
  /* 0028 */ CRITICAL_SECTION m_CS;

  NRecycleObjectPool(const int in_MaxObjCnt);
  virtual ~NRecycleObjectPool();
  void* ScalarDeletingDestructor(unsigned char flags);
  virtual NRecycleObject* Get();
  // INLINED
  virtual void Put(NRecycleObject* in_pObject) {
    NSyncObject sync(m_CS);
    if (in_pObject != nullptr) {
      std::list<NRecycleObject*>::iterator iter = std::find(m_List.begin(), m_List.end(), in_pObject);
      if (iter != m_List.end()) {
        m_Queue.push_back(in_pObject);
      }
    }
  }
};

// OFFSET: 0x0040D1A2
// FUNCTION: fn_00460
// OFFSET: 0x0040D13D
// FUNCTION: fn_00459
template <class T>
NRecycleObjectPool<T>::NRecycleObjectPool(const int in_MaxObjCnt) : m_MaxObjCnt(in_MaxObjCnt) {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  m_bOK = true;
}

template NRecycleObjectPool<CConnectDBLogWork>::NRecycleObjectPool(const int);
template NRecycleObjectPool<CPeakConcurrentUserDBLogWork>::NRecycleObjectPool(const int);

// OFFSET: 0x0040D207
// FUNCTION: fn_00461
CAsyncDBLogRecycleObjectPoolMgr::CAsyncDBLogRecycleObjectPoolMgr() : m_bOK(false) {
  if (this->Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x0040D2D8
// FUNCTION: fn_00463
// OFFSET: 0x0040D246
// FUNCTION: fn_00462
template <class T>
NRecycleObjectPool<T>::~NRecycleObjectPool() {
  for (std::list<NRecycleObject*>::iterator iter = m_List.begin(); iter != m_List.end(); ++iter) {
    delete *iter;
  }
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x0040D3BC
// FUNCTION: fn_00465
CAsyncDBLogRecycleObjectPoolMgr::~CAsyncDBLogRecycleObjectPoolMgr() {
}

// OFFSET: 0x0040D48B
// FUNCTION: fn_00469
// OFFSET: 0x0040D469
// FUNCTION: fn_00468
template <class T>
void* NRecycleObjectPool<T>::ScalarDeletingDestructor(unsigned char flags) {
  this->NRecycleObjectPool<T>::~NRecycleObjectPool();
  if (flags & 1) {
    ::operator delete(this, sizeof(NRecycleObjectPool<T>));
  }
  return this;
}

template void* NRecycleObjectPool<CConnectDBLogWork>::ScalarDeletingDestructor(unsigned char flags);
template void* NRecycleObjectPool<CPeakConcurrentUserDBLogWork>::ScalarDeletingDestructor(unsigned char flags);

// OFFSET: 0x0040D58D
// FUNCTION: fn_00473
// OFFSET: 0x0040D4F2
// FUNCTION: fn_00472
template <class T>
NRecycleObject* NRecycleObjectPool<T>::Get() {
  NSyncObject sync(m_CS);
  T* object = nullptr;
  if (m_Queue.size() < m_MaxObjCnt) {
    object = new (std::nothrow) T();
    if (object == nullptr) {
      return nullptr;
    }
    m_List.push_back(object);
  } else {
    object = static_cast<T*>(m_Queue.front());
    m_Queue.pop_front();
  }
  object->Init();
  return object;
}

template NRecycleObject* NRecycleObjectPool<CConnectDBLogWork>::Get();
template NRecycleObject* NRecycleObjectPool<CPeakConcurrentUserDBLogWork>::Get();

// OFFSET: 0x0040D628
// FUNCTION: fn_00474
bool CAsyncDBLogRecycleObjectPoolMgr::Create() {
  using PoolEntry = std::pair<const char*, NRecycleObjectPoolInter*>;

  if (!m_PoolMap.insert(PoolEntry(CPeakConcurrentUserDBLogWork::m_Name, new (std::nothrow) NRecycleObjectPool<CPeakConcurrentUserDBLogWork>(100))).second) {
    return false;
  }
  if (!m_PoolMap.insert(PoolEntry(CConnectDBLogWork::m_Name, new (std::nothrow) NRecycleObjectPool<CConnectDBLogWork>(100))).second) {
    return false;
  }
  return true;
}
