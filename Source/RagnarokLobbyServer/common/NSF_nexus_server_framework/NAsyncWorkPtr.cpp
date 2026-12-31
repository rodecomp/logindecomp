#include "NAsyncWorkPtr.h"
#include "NAsyncWork.h"
#include "NRecycleObjectPoolMgr.h"

// OFFSET: 0x004247B3
// FUNCTION: fn_01308
NAsyncWorkPtr::NAsyncWorkPtr(const NAsyncWorkPtr& in_rhs)
  : m_pPoolMgr(in_rhs.m_pPoolMgr), m_pAsyncWork(in_rhs.m_pAsyncWork) {
  const_cast<NAsyncWorkPtr&>(in_rhs).m_pPoolMgr = nullptr;
  const_cast<NAsyncWorkPtr&>(in_rhs).m_pAsyncWork = nullptr;
}

// OFFSET: 0x004247D9
// FUNCTION: fn_01309
NAsyncWorkPtr::NAsyncWorkPtr(NRecycleObjectPoolMgr* in_pPoolMgr, const std::string in_Name)
  : m_pPoolMgr(in_pPoolMgr), m_pAsyncWork(nullptr) {
  if (m_pPoolMgr != nullptr) {
    m_pAsyncWork = static_cast<NAsyncWork*>(m_pPoolMgr->Get(in_Name));
  }
}

// OFFSET: 0x0042483E
// FUNCTION: fn_01310
NAsyncWorkPtr::~NAsyncWorkPtr() {
  if (m_pAsyncWork != nullptr) {
    m_pPoolMgr->Put(m_pAsyncWork->GetName(), m_pAsyncWork);
    m_pAsyncWork = nullptr;
  }
}
