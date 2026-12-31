#include "CAsyncDBLogRecycleObjectPoolMgr.h"

// OFFSET: 0x0040D207
// FUNCTION: fn_00461
CAsyncDBLogRecycleObjectPoolMgr::CAsyncDBLogRecycleObjectPoolMgr() : m_bOK(false) {
  if (this->Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x0040D3BC
// FUNCTION: fn_00465
CAsyncDBLogRecycleObjectPoolMgr::~CAsyncDBLogRecycleObjectPoolMgr() {
}