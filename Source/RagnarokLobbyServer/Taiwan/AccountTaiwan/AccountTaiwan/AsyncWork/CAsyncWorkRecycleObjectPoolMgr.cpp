#include "CAsyncWorkRecycleObjectPoolMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/work/CGoogleOTPAsyncWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/work/CLoginAsyncWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/work/CUserKickAsyncWork.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObjectPool.h"

#include <new>
#include <utility>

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

// OFFSET: 0x0040EF5D
// FUNCTION: fn_00546
bool CAsyncWorkRecycleObjectPoolMgr::Create() {
  if (!m_PoolMap.insert(std::pair<const char*, NRecycleObjectPoolInter*>(
        CGoogleOTPAsyncWork::m_Name, new (std::nothrow) NRecycleObjectPool<CGoogleOTPAsyncWork>(100))).second) {
    return false;
  }

  if (!m_PoolMap.insert(std::pair<const char*, NRecycleObjectPoolInter*>(
        CLoginAsyncWork::m_Name, new (std::nothrow) NRecycleObjectPool<CLoginAsyncWork>(100))).second) {
    return false;
  }

  if (!m_PoolMap.insert(std::pair<const char*, NRecycleObjectPoolInter*>(
        CUserKickAsyncWork::m_Name, new (std::nothrow) NRecycleObjectPool<CUserKickAsyncWork>(10))).second) {
    return false;
  }

  return true;
}
