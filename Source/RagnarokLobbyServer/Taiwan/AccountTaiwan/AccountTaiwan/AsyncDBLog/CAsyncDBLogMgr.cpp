#include "CAsyncDBLogMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncDBLog/work/CConnectDBLogWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncDBLog/work/CPeakConcurrentUserDBLogWork.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWorkPtr.h"

#include <new>

// GLOBAL: gl_00105
CAsyncDBLogMgr* CAsyncDBLogMgr::m_cpSelf = nullptr;

// OFFSET: 0x0040CACF
// FUNCTION: fn_00437
CAsyncDBLogMgr::CAsyncDBLogMgr(const unsigned int in_ThreadNum) : NAsyncWorkMgr(in_ThreadNum) {
  m_bOK = true;
}

// OFFSET: 0x0040CB10
// FUNCTION: fn_00438
CAsyncDBLogMgr::~CAsyncDBLogMgr() {
}

// OFFSET: 0x0040CB86
// FUNCTION: fn_00440
bool CAsyncDBLogMgr::CreateInstance(const unsigned int in_ThreadNum) {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAsyncDBLogMgr(in_ThreadNum);
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  return true;
}

// OFFSET: 0x0040CBF4
// FUNCTION: fn_00441
void CAsyncDBLogMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040CC0D
// FUNCTION: fn_00442
void CAsyncDBLogMgr::AddConnectDBLog(const unsigned char in_Type, const unsigned int in_AID, const std::string in_ID, const NIPAddr in_IPAddr) {
  NAsyncWorkPtr work(&m_RecycleObjectPoolMgr, CConnectDBLogWork::m_Name);
  CConnectDBLogWork* pWork = static_cast<CConnectDBLogWork*>(work.Get());
  if (pWork != nullptr) {
    pWork->Set(in_Type, in_AID, in_ID, in_IPAddr);
    this->Push(work);
  }
}

// OFFSET: 0x0040CCD0
// FUNCTION: fn_00443
void CAsyncDBLogMgr::AddPeakConcurrentUserDBLog(const int in_SID, const std::string in_ServerName, const int in_UserCount) {
  NAsyncWorkPtr work(&m_RecycleObjectPoolMgr, CPeakConcurrentUserDBLogWork::m_Name);
  CPeakConcurrentUserDBLogWork* pWork = static_cast<CPeakConcurrentUserDBLogWork*>(work.Get());
  if (pWork != nullptr) {
    pWork->Set(in_SID, in_ServerName, in_UserCount);
    this->Push(work);
  }
}
