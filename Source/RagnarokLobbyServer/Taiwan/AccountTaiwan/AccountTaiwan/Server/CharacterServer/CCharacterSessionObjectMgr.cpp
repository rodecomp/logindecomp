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

class CCharacterSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  /* 0028 */ char hiddenMembers_0028[0x9C];

  CCharacterSessionObject();
  virtual ~CCharacterSessionObject();
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual void Init();
};

static_assert(sizeof(CCharacterSessionObject) == 0xC4, "");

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

// OFFSET: 0x00415019
// FUNCTION: fn_00798
template <class T>
NRecycleObjectPool<T>::NRecycleObjectPool(const int in_MaxObjCnt) : m_MaxObjCnt(in_MaxObjCnt) {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  m_bOK = true;
}

// OFFSET: 0x004150B3
// FUNCTION: fn_00800
template <class T>
NRecycleObjectPool<T>::~NRecycleObjectPool() {
  for (std::list<NRecycleObject*>::iterator iter = m_List.begin(); iter != m_List.end(); ++iter) {
    delete *iter;
  }
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x004151CB
// FUNCTION: fn_00804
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

class CCharacterSessionObjectMgr : public NRecycleObjectPool<CCharacterSessionObject> {
public:
  /* 0040 */ bool m_bOK;

  CCharacterSessionObjectMgr(const int in_MaxObjCnt);
  virtual ~CCharacterSessionObjectMgr();
  virtual NRecycleObject* Get();
  virtual CCharacterSessionObject* GetSession();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(CCharacterSessionObjectMgr) == 0x44, "");

// OFFSET: 0x0041507E
// FUNCTION: fn_00799
CCharacterSessionObjectMgr::CCharacterSessionObjectMgr(const int in_MaxObjCnt)
  : NRecycleObjectPool<CCharacterSessionObject>(in_MaxObjCnt), m_bOK(true) {
}

// OFFSET: 0x00415145
// FUNCTION: fn_00801
CCharacterSessionObjectMgr::~CCharacterSessionObjectMgr() {
}

// OFFSET: 0x00415276
// FUNCTION: fn_00805
NRecycleObject* CCharacterSessionObjectMgr::Get() {
  return CCharacterSessionObjectMgr::GetSession();
}

// OFFSET: 0x00415286
// FUNCTION: fn_00806
CCharacterSessionObject* CCharacterSessionObjectMgr::GetSession() {
  NRecycleObject* object = NRecycleObjectPool<CCharacterSessionObject>::Get();
  return (object != nullptr) ? static_cast<CCharacterSessionObject*>(object) : nullptr;
}
