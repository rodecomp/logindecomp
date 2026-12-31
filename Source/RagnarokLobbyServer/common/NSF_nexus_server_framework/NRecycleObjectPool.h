#pragma once

#include "NRecycleObject.h"
#include "NRecycleObjectPoolInter.h"
#include "NSyncObject.h"

#include <algorithm>
#include <deque>
#include <list>
#include <new>
#include <windows.h>

template <typename T>
class NRecycleObjectPool : public NRecycleObjectPoolInter {
public:
  /* 0004 */ bool m_bOK;
  /* 0008 */ std::deque<NRecycleObject*> m_FreeObjQueue;
  /* 001C */ std::list<NRecycleObject*> m_AllObjList;
  /* 0024 */ const unsigned int m_MinimumObjectCnt;
  /* 0028 */ CRITICAL_SECTION m_CS;

  // OFFSET: 0x0040EA65
  // FUNCTION: fn_00533
  // OFFSET: 0x0040EA00
  // FUNCTION: fn_00532
  // OFFSET: 0x0040E99B
  // FUNCTION: fn_00531
  NRecycleObjectPool(const unsigned int in_MinimumObjectCnt) : m_MinimumObjectCnt(in_MinimumObjectCnt) {
    m_bOK = false;
    InitializeCriticalSection(&m_CS);
    m_bOK = true;
  }

  // OFFSET: 0x0040EC2D
  // FUNCTION: fn_00537
  // OFFSET: 0x0040EB9B
  // FUNCTION: fn_00536
  // OFFSET: 0x0040EB09
  // FUNCTION: fn_00535
  virtual ~NRecycleObjectPool() {
    for (std::list<NRecycleObject*>::iterator iter = m_AllObjList.begin(); iter != m_AllObjList.end(); ++iter) {
      delete *iter;
    }
    DeleteCriticalSection(&m_CS);
  }

  // OFFSET: 0x0040EEC2
  // FUNCTION: fn_00545
  // OFFSET: 0x0040EE24
  // FUNCTION: fn_00544
  // OFFSET: 0x0040ED89
  // FUNCTION: fn_00543
  NRecycleObject* Get() override {
    NSyncObject sync(m_CS);
    if (m_FreeObjQueue.size() < m_MinimumObjectCnt) {
      T* pObj = new (std::nothrow) T();
      if (pObj == nullptr) {
        return nullptr;
      }
      m_AllObjList.push_back(pObj);
      pObj->Init();
      return pObj;
    }

    NRecycleObject* pObj = m_FreeObjQueue.front();
    m_FreeObjQueue.pop_front();
    pObj->Init();
    return pObj;
  }

  // OFFSET: 0x0040D6D8
  // FUNCTION: fn_00475
  void Put(NRecycleObject* in_pObject) override {
    NSyncObject sync(m_CS);
    if (in_pObject == nullptr) {
      return;
    }
    if (std::find(m_AllObjList.begin(), m_AllObjList.end(), in_pObject) != m_AllObjList.end()) {
      m_FreeObjQueue.push_back(in_pObject);
    }
  }
};
