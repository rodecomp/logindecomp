#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObjectPoolInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <windows.h>
#include <algorithm>
#include <deque>
#include <list>
#include <new>

class CUserSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  /* 0028 */ char hiddenMembers_0028[0xD8];

  CUserSessionObject();
  virtual ~CUserSessionObject();
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual void Init();
};

static_assert(sizeof(CUserSessionObject) == 0x100, "");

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

// OFFSET: 0x0041792F
// FUNCTION: fn_00899
template <class T>
NRecycleObjectPool<T>::NRecycleObjectPool(const int in_MaxObjCnt) : m_MaxObjCnt(in_MaxObjCnt) {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  m_bOK = true;
}

// OFFSET: 0x004179C9
// FUNCTION: fn_00901
template <class T>
NRecycleObjectPool<T>::~NRecycleObjectPool() {
  for (std::list<NRecycleObject*>::iterator iter = m_List.begin(); iter != m_List.end(); ++iter) {
    delete *iter;
  }
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x00417A9D
// FUNCTION: fn_00903
template <class T>
void* NRecycleObjectPool<T>::ScalarDeletingDestructor(unsigned char flags) {
  this->NRecycleObjectPool<T>::~NRecycleObjectPool();
  if (flags & 1) {
    ::operator delete(this, sizeof(NRecycleObjectPool<T>));
  }
  return this;
}

template void* NRecycleObjectPool<CUserSessionObject>::ScalarDeletingDestructor(unsigned char flags);

// OFFSET: 0x00417AE1
// FUNCTION: fn_00905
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


class CUserSessionObjectMgr : public NRecycleObjectPool<CUserSessionObject> {
public:
  /* 0040 */ bool m_bOK;

  CUserSessionObjectMgr(const int in_MaxObjCnt);
  virtual ~CUserSessionObjectMgr();
  void* ScalarDeletingDestructor(unsigned char flags);
  virtual NRecycleObject* Get();
  virtual CUserSessionObject* GetSession();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(CUserSessionObjectMgr) == 0x44, "");

// OFFSET: 0x00417994
// FUNCTION: fn_00900
CUserSessionObjectMgr::CUserSessionObjectMgr(const int in_MaxObjCnt)
  : NRecycleObjectPool<CUserSessionObject>(in_MaxObjCnt), m_bOK(true) {
}

// OFFSET: 0x00417A5B
// FUNCTION: fn_00902
CUserSessionObjectMgr::~CUserSessionObjectMgr() {
}

// OFFSET: 0x00417ABF
// FUNCTION: fn_00904
void* CUserSessionObjectMgr::ScalarDeletingDestructor(unsigned char flags) {
  this->CUserSessionObjectMgr::~CUserSessionObjectMgr();
  if (flags & 1) {
    ::operator delete(this, sizeof(CUserSessionObjectMgr));
  }
  return this;
}

// OFFSET: 0x00417B8C
// FUNCTION: fn_00906
NRecycleObject* CUserSessionObjectMgr::Get() {
  return CUserSessionObjectMgr::GetSession();
}

// OFFSET: 0x00417B9C
// FUNCTION: fn_00907
CUserSessionObject* CUserSessionObjectMgr::GetSession() {
  NRecycleObject* object = NRecycleObjectPool<CUserSessionObject>::Get();
  return (object != nullptr) ? static_cast<CUserSessionObject*>(object) : nullptr;
}
