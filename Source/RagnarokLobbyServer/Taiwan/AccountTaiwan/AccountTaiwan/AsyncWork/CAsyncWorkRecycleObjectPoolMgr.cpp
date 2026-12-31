#include "CAsyncWorkRecycleObjectPoolMgr.h"

// OFFSET: 0x0040EACA
// FUNCTION: fn_00534
CAsyncWorkRecycleObjectPoolMgr::CAsyncWorkRecycleObjectPoolMgr() : m_bOK(false) {
  if (this->Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x0040ECBF
// FUNCTION: fn_00538
CAsyncWorkRecycleObjectPoolMgr::~CAsyncWorkRecycleObjectPoolMgr() {
}
