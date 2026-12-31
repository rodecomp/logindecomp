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

class CAdminSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  /* 0028 */ char unknown_0028[0x7C];

  CAdminSessionObject();
  virtual ~CAdminSessionObject();
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual void Init();
};

static_assert(sizeof(CAdminSessionObject) == 0xA4, "");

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

// OFFSET: 0x00412FC0
// FUNCTION: fn_00700
template <class T>
NRecycleObjectPool<T>::NRecycleObjectPool(const int in_MaxObjCnt) : m_MaxObjCnt(in_MaxObjCnt) {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  m_bOK = true;
}

// OFFSET: 0x0041305A
// FUNCTION: fn_00702
template <class T>
NRecycleObjectPool<T>::~NRecycleObjectPool() {
  for (std::list<NRecycleObject*>::iterator iter = m_List.begin(); iter != m_List.end(); ++iter) {
    delete *iter;
  }
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x0041312E
// FUNCTION: fn_00704
template <class T>
void* NRecycleObjectPool<T>::ScalarDeletingDestructor(unsigned char flags) {
  this->NRecycleObjectPool<T>::~NRecycleObjectPool();
  if (flags & 1) {
    ::operator delete(this, sizeof(NRecycleObjectPool<T>));
  }
  return this;
}

template void* NRecycleObjectPool<CAdminSessionObject>::ScalarDeletingDestructor(unsigned char flags);

// OFFSET: 0x00413172
// FUNCTION: fn_00706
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

class CAdminSessionObjectMgr : public NRecycleObjectPool<CAdminSessionObject> {
public:
  /* 0040 */ bool m_bOK;

  CAdminSessionObjectMgr(const int in_MaxObjCnt);
  virtual ~CAdminSessionObjectMgr();
  void* ScalarDeletingDestructor(unsigned char flags);
  virtual NRecycleObject* Get();
  virtual CAdminSessionObject* GetSession();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(CAdminSessionObjectMgr) == 0x44, "");

// OFFSET: 0x00413025
// FUNCTION: fn_00701
CAdminSessionObjectMgr::CAdminSessionObjectMgr(const int in_MaxObjCnt)
  : NRecycleObjectPool<CAdminSessionObject>(in_MaxObjCnt), m_bOK(true) {
}

// OFFSET: 0x004130EC
// FUNCTION: fn_00703
CAdminSessionObjectMgr::~CAdminSessionObjectMgr() {
}

// OFFSET: 0x00413150
// FUNCTION: fn_00705
void* CAdminSessionObjectMgr::ScalarDeletingDestructor(unsigned char flags) {
  this->CAdminSessionObjectMgr::~CAdminSessionObjectMgr();
  if (flags & 1) {
    ::operator delete(this, sizeof(CAdminSessionObjectMgr));
  }
  return this;
}

// OFFSET: 0x0041321D
// FUNCTION: fn_00707
NRecycleObject* CAdminSessionObjectMgr::Get() {
  return CAdminSessionObjectMgr::GetSession();
}

// OFFSET: 0x0041322D
// FUNCTION: fn_00708
CAdminSessionObject* CAdminSessionObjectMgr::GetSession() {
  NRecycleObject* object = NRecycleObjectPool<CAdminSessionObject>::Get();
  return (object != nullptr) ? static_cast<CAdminSessionObject*>(object) : nullptr;
}
