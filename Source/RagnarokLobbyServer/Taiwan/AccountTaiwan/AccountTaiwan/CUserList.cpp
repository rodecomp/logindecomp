#include "CUserList.h"

#include <new>

// GLOBAL: gl_00035
CUserList* CUserList::m_cpSelf = nullptr;

// OFFSET: 0x0040952A
// FUNCTION: fn_00342
CUserList::CUserList() : m_nConnectedUserCount(0) {
  m_bOK = true;
}

// OFFSET: 0x00409636
// FUNCTION: fn_00346
CUserList::~CUserList() {
}

// OFFSET: 0x004096A4
// FUNCTION: fn_00348
bool CUserList::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CUserList();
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

// OFFSET: 0x00409743
// FUNCTION: fn_00350
void CUserList::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040970E
// FUNCTION: fn_00349
void CUserList::Delete(const unsigned int in_AID) {
  auto iter = m_list.find(in_AID);
  if (iter != m_list.end()) {
    m_list.erase(iter);
  }
}

// OFFSET: 0x0040975B
// FUNCTION: fn_00351
SUserData* CUserList::Find(const unsigned int in_AID) {
  auto iter = m_list.find(in_AID);
  return iter == m_list.end() ? nullptr : &iter->second;
}

// OFFSET: 0x0040978C
// FUNCTION: fn_00352
std::pair<bool, SUserData> CUserList::Get(const unsigned int in_AID) {
  auto iter = m_list.find(in_AID);
  if (iter != m_list.end()) {
    return std::pair<bool, SUserData>(true, iter->second);
  }
  return std::pair<bool, SUserData>(false, SUserData());
}

// OFFSET: 0x004097F3
// FUNCTION: fn_00353
void CUserList::Insert(const unsigned int in_AID, const SUserData& in_Data) {
  auto iter = m_list.find(in_AID);
  if (iter != m_list.end()) {
    if (!iter->second.m_bIsConnected && in_Data.m_bIsConnected) {
      ++m_nConnectedUserCount;
    }
    iter->second = in_Data;
  } else {
    if (in_Data.m_bIsConnected) {
      ++m_nConnectedUserCount;
    }
    m_list[in_AID] = in_Data;
  }
}

// OFFSET: 0x0040986B
// FUNCTION: fn_00354
void CUserList::UpdateVerifyTime(const unsigned int in_AID, const unsigned long in_ExpireTime) {
  auto iter = m_list.find(in_AID);
  if (iter != m_list.end()) {
    iter->second.m_dwExpireTime = in_ExpireTime;
  }
}
