#include "CAsyncWorkMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/work/CGoogleOTPAsyncWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/work/CLoginAsyncWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/work/CUserKickAsyncWork.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWorkPtr.h"

#include <new>

// GLOBAL: gl_00038
CAsyncWorkMgr* CAsyncWorkMgr::m_cpSelf = nullptr;

struct MyAsyncWorkMgr : CAsyncWorkMgr {
  CAsyncWorkMgr* Delete(unsigned char flag);
};

// OFFSET: 0x0040E640
// FUNCTION: fn_00523
CAsyncWorkMgr::CAsyncWorkMgr(const unsigned int in_ThreadNum) : NAsyncWorkMgr(in_ThreadNum) {
  m_bOK = true;
}

// OFFSET: 0x0040E681
// FUNCTION: fn_00524
CAsyncWorkMgr::~CAsyncWorkMgr() {
}

// OFFSET: 0x0040E6D5
// FUNCTION: fn_00525
CAsyncWorkMgr* MyAsyncWorkMgr::Delete(unsigned char flag) {
  this->CAsyncWorkMgr::~CAsyncWorkMgr();
  if (flag & 1) {
    ::operator delete(this, 0x54);
  }
  return this;
}

// OFFSET: 0x0040E6F7
// FUNCTION: fn_00526
bool CAsyncWorkMgr::CreateInstance(const unsigned int in_ThreadNum) {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAsyncWorkMgr(in_ThreadNum);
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

// OFFSET: 0x0040E765
// FUNCTION: fn_00527
void CAsyncWorkMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040E77E
// FUNCTION: fn_00528
void CAsyncWorkMgr::RequestGoogleOTP(const unsigned int in_SessionID, const std::string in_AccountID, const std::string in_OTPCode) {
  NAsyncWorkPtr work(&m_RecycleObjectPoolMgr, CGoogleOTPAsyncWork::m_Name);
  CGoogleOTPAsyncWork* pWork = static_cast<CGoogleOTPAsyncWork*>(work.Get());
  if (pWork != nullptr) {
    pWork->Set(in_SessionID, in_AccountID, in_OTPCode);
    this->Push(work);
  }
}

// OFFSET: 0x0040E841
// FUNCTION: fn_00529
void CAsyncWorkMgr::RequestLogin(const unsigned int in_SessionID, const std::string in_ID, const std::string in_Passwd) {
  NAsyncWorkPtr work(&m_RecycleObjectPoolMgr, CLoginAsyncWork::m_Name);
  CLoginAsyncWork* pWork = static_cast<CLoginAsyncWork*>(work.Get());
  if (pWork != nullptr) {
    pWork->Set(in_SessionID, in_ID, in_Passwd);
    this->Push(work);
  }
}

// OFFSET: 0x0040E904
// FUNCTION: fn_00530
void CAsyncWorkMgr::RequestUserKick(const unsigned int in_SessionID, const std::string in_ID) {
  NAsyncWorkPtr work(&m_RecycleObjectPoolMgr, CUserKickAsyncWork::m_Name);
  CUserKickAsyncWork* pWork = static_cast<CUserKickAsyncWork*>(work.Get());
  if (pWork != nullptr) {
    pWork->Set(in_SessionID, in_ID);
    this->Push(work);
  }
}
