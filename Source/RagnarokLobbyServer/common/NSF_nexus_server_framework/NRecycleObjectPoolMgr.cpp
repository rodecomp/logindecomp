#include "NRecycleObjectPoolMgr.h"

// OFFSET: 0x004248C4
// FUNCTION: fn_01312
NRecycleObjectPoolMgr::NRecycleObjectPoolMgr() : m_PoolMap() {
  m_bOK = true;
}

// OFFSET: 0x004248F7
// FUNCTION: fn_01313
NRecycleObjectPoolMgr::~NRecycleObjectPoolMgr() {
}

// OFFSET: 0x00424965
// FUNCTION: fn_01315
NRecycleObject* NRecycleObjectPoolMgr::Get(const std::string in_Name) {
  stdext::hash_map<std::string, NRecycleObjectPoolInter*>::iterator iter = m_PoolMap.find(in_Name);
  if (iter == m_PoolMap.end()) {
    return nullptr;
  }
  return iter->second->Get();
}

// OFFSET: 0x004249AF
// FUNCTION: fn_01316
void NRecycleObjectPoolMgr::Put(const std::string in_Name, NRecycleObject* in_pObject) {
  if (this == nullptr) {
    return;
  }
  stdext::hash_map<std::string, NRecycleObjectPoolInter*>::iterator iter = m_PoolMap.find(in_Name);
  if (iter == m_PoolMap.end()) {
    return;
  }
  iter->second->Put(in_pObject);
}
